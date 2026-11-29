/* Original agaboot AST1 envelope; native payload ABI is separately versioned. */
#ifndef FRF_SNAP_SLOT_H
#define FRF_SNAP_SLOT_H
#include "frf_snap_ranges.h"
#include <string.h>
#include <stddef.h>
#include "frf_snap_lay3.h"
#define FRF_SLOT_MAGIC 0x41535431u /* AST1 */
#define FRF_SLOT_VERSION 0x46520156u /* native payload, not hybrid CIA state */
#define FRF_SLOT_BYTES (40u<<20)
#define FRF_SLOT_HDR_BYTES 4096u
struct frf_slot_header {
 uint32_t magic,session,seq,version,dirty,from_disk,bytes;
 uint32_t checksum,pc,slave,expmem;
 uint32_t ctx_bytes,cia_bytes,aga_bytes,chip_bytes,fast_bytes,nranges,header_checksum,slave_hash,layout_checksum,game_mask_lo,game_mask_hi;
 struct frf_snap_range ranges[FRF_SNAP_RANGE_MAX];
};
_Static_assert(offsetof(struct frf_slot_header,dirty)==16 && offsetof(struct frf_slot_header,bytes)==24, "original agaboot ABI");
_Static_assert(sizeof(struct frf_slot_header)<=FRF_LAY_OFF, "LAY3 offset");
static inline uint32_t frf_slot_hash(const uint8_t *p,size_t n){
 uint32_t h=2166136261u;for(size_t i=0;i<n;i++)h=(h^p[i])*16777619u;return h;
}
/* AGA-STORM 1.123-1: only the slave's BaseMem belongs to the game.
 * Reject invalid sizes rather than silently restoring all Chip RAM. */
static inline int frf_snap_chip_span_valid(uint32_t base,uint32_t installed){
    return base>=0x400u && !(base&1u) && base<=installed && installed<=(2u<<20);
}
static inline int frf_slot_layout(struct frf_slot_header *h,size_t cap){
 if(!h||cap<FRF_SLOT_HDR_BYTES||!h->ctx_bytes||h->ctx_bytes>4096||
    !h->cia_bytes||h->cia_bytes>4096||!h->aga_bytes||h->aga_bytes>(8u<<20)||
    !frf_snap_chip_span_valid(h->chip_bytes,2u<<20)||!h->nranges||
    !frf_snap_list_valid(h->ranges,h->nranges,FRF_SNAP_RANGE_MAX))return 0;
 uint64_t fast=0;
 for(uint32_t i=0;i<h->nranges;i++)fast+=h->ranges[i].bytes;
 uint64_t total=FRF_SLOT_HDR_BYTES+(uint64_t)h->ctx_bytes+h->cia_bytes+h->aga_bytes+h->chip_bytes+fast;
 if(fast>FRF_SNAP_FAST_MAX||total>cap||total>UINT32_MAX)return 0;
 h->fast_bytes=(uint32_t)fast;h->bytes=(uint32_t)total;return 1;
}
/* Header CRC also covers the saved range list and execution address.
 * Magic is published last, so hash a canonical copy with magic/checksum zero. */
static inline uint32_t frf_slot_header_hash(const struct frf_slot_header *h){
    struct frf_slot_header c=*h;c.magic=0;c.header_checksum=0;
    return frf_slot_hash((const uint8_t*)&c,sizeof c);
}
static inline uint64_t frf_slot_game_mask(const struct frf_slot_header *h){
 return ((uint64_t)h->game_mask_hi<<32)|h->game_mask_lo;
}
static inline int frf_slot_disk_header_valid(const uint8_t *src,size_t cap){
 if(cap<FRF_SLOT_HDR_BYTES)return 0;
 const struct frf_slot_header *h=(const struct frf_slot_header *)src;
 struct frf_slot_header c=*h;
 const struct frf_lay3 *l=(const struct frf_lay3 *)(src+FRF_LAY_OFF);
 if(h->magic!=FRF_SLOT_MAGIC||h->version!=FRF_SLOT_VERSION||
    h->header_checksum!=frf_slot_header_hash(h)||!frf_slot_layout(&c,FRF_SLOT_BYTES)||
    c.bytes!=h->bytes||c.fast_bytes!=h->fast_bytes||
    !frf_lay_valid(l)||h->layout_checksum!=frf_slot_hash((const uint8_t*)l,sizeof *l))return 0;
 uint64_t m=frf_slot_game_mask(h);
 if(!m||(h->nranges<64&&(m>>h->nranges)))return 0;
 for(unsigned i=0;i<h->nranges;i++)
    if(h->ranges[i].addr<l->a0||frf_snap_end(h->ranges[i])>l->aend)return 0;
 return 1;
}
static inline int frf_slot_disk_valid(const uint8_t *src,size_t cap){
 if(!frf_slot_disk_header_valid(src,cap))return 0;
 const struct frf_slot_header *h=(const struct frf_slot_header *)src;
 return h->bytes<=cap&&h->checksum==frf_slot_hash(src+FRF_SLOT_HDR_BYTES,h->bytes-FRF_SLOT_HDR_BYTES);
}
/* AGA-STORM 1.123-1: the slave, ExpMem and KickEmu blocks are game-owned;
 * other WHDLoad allocations may contain the previous OS's pointers.
 * Validate block allocation metadata on both sides, and leave the live
 * allocator header untouched even in game-owned blocks on disk restore. */
static inline uint32_t frf_disk_be32(const uint8_t *p){
 return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static inline int frf_disk_block_kind(struct frf_snap_range r,uint32_t slave,uint32_t exp,const uint8_t *p){
 if(r.bytes<12||frf_disk_be32(p)!=r.addr||frf_disk_be32(p+4)!=r.bytes)return -1;
 return ((uint64_t)slave>=r.addr+8ull&&(uint64_t)slave+64<=frf_snap_end(r))||
        (exp&&(uint64_t)exp>=r.addr+8ull&&(uint64_t)exp<frf_snap_end(r))||
        (r.bytes>=16&&frf_disk_be32(p+8)==0x11144ef9u);
}
static inline int frf_disk_address_owned(const struct frf_snap_range *r,size_t n,uint64_t mask,uint32_t chip,uint32_t addr,uint32_t bytes){
 if(!bytes)return 0;
 if((uint64_t)addr+bytes<=chip)return 1;
 for(size_t i=0;i<n;i++)
    if((mask&(UINT64_C(1)<<i))&&(uint64_t)addr>=r[i].addr+8ull&&
       (uint64_t)addr+bytes<=frf_snap_end(r[i]))return 1;
 return 0;
}
/* Call only after complete preflight; no checks or fallible operation
 * after the commit point. Leave allocator metadata and non-game bytes live. */
static inline void frf_disk_copy_block(uint8_t *dst,const uint8_t *src,size_t bytes,int owned){
 if(owned&&bytes>8)memcpy(dst+8,src+8,bytes-8);
}
static inline int frf_slot_validate(const struct frf_slot_header *h,size_t cap,
   uint32_t session,uint32_t slave,uint32_t exp,const struct frf_snap_range *game,size_t ng,
   size_t ctx_bytes,size_t cia_bytes,size_t aga_bytes,size_t chip_bytes,
   const uint8_t *payload)
{
    if(!h||!payload||h->magic!=FRF_SLOT_MAGIC||h->version!=FRF_SLOT_VERSION||
       h->session!=session||h->slave!=slave||h->expmem!=exp||
       h->nranges!=ng||ng>FRF_SNAP_RANGE_MAX||!game||
       h->ctx_bytes!=ctx_bytes||h->cia_bytes!=cia_bytes||h->aga_bytes!=aga_bytes||
       h->chip_bytes!=chip_bytes||h->header_checksum!=frf_slot_header_hash(h))return 0;
    struct frf_slot_header c=*h;
    if(!frf_slot_layout(&c,cap)||c.bytes!=h->bytes||c.fast_bytes!=h->fast_bytes)return 0;
    for(size_t i=0;i<ng;i++)
        if(h->ranges[i].addr!=game[i].addr||h->ranges[i].bytes!=game[i].bytes)return 0;
    return h->checksum==frf_slot_hash(payload,h->bytes-FRF_SLOT_HDR_BYTES);
}
#endif
