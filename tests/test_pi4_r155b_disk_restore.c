#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../machine/arm/frf_snap_slot.h"
#include "../machine/arm/frf_snap_pack.h"
static void be(uint8_t *p,uint32_t v){p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;}
int main(void){
 struct frf_slot_header h={0};
 struct frf_snap_range g[]={{0x1000ff8,0x1008},{0x1003ff8,0x1008},{0x1006ff8,0x1008}};
 h.magic=FRF_SLOT_MAGIC;h.version=FRF_SLOT_VERSION;h.session=7;h.pc=g[0].addr+8;
 h.slave=h.pc;h.expmem=0;h.ctx_bytes=256;h.cia_bytes=96;h.aga_bytes=2048;h.chip_bytes=4096;
 h.nranges=3;memcpy(h.ranges,g,sizeof g);h.game_mask_lo=5;
 assert(frf_slot_layout(&h,FRF_SLOT_BYTES));
 size_t n=h.bytes;uint8_t *src=calloc(1,n),*packed=malloc(n+n/128+256),*round=malloc(n);
 assert(src&&packed&&round);
 struct frf_lay3 *l=(struct frf_lay3*)(src+FRF_LAY_OFF);
 l->magic=FRF_LAY_MAGIC;l->lower=0x1000000;l->upper=0x1020000;l->a0=g[0].addr;
 l->aend=frf_snap_end(g[2]);l->thr=g[0].bytes;l->win0=l->lower;l->win1=l->aend;
 l->n=1;l->s[0]=l->lower;l->e[0]=l->aend;l->free_above=l->upper-l->aend;
 assert(frf_lay_valid(l));
 uint8_t *p=src+FRF_SLOT_HDR_BYTES+h.ctx_bytes+h.cia_bytes+h.aga_bytes+h.chip_bytes;
 for(unsigned i=0;i<3;i++){
  memset(p,0x50+i,g[i].bytes);be(p,g[i].addr);be(p+4,g[i].bytes);
  if(i==2)be(p+8,0x11144ef9);
  assert(frf_disk_block_kind(g[i],h.slave,0,p)==(i!=1));
  p+=g[i].bytes;
 }
 h.layout_checksum=frf_slot_hash((uint8_t*)l,sizeof *l);
 h.checksum=frf_slot_hash(src+FRF_SLOT_HDR_BYTES,n-FRF_SLOT_HDR_BYTES);
 h.header_checksum=frf_slot_header_hash(&h);memcpy(src,&h,sizeof h);
 assert(frf_slot_disk_valid(src,n));
 assert(frf_slot_disk_header_valid(src,FRF_SLOT_HDR_BYTES));
 assert(!frf_slot_disk_valid(src,n-1));
 size_t z=frf_snap_pack(src,n,packed,n+n/128+256);
 assert(z&&frf_snap_unpack(packed,z,round,n)&&!memcmp(src,round,n));
 assert(frf_slot_disk_valid(round,n));
 assert(!frf_snap_unpack(packed,z-1,round,n));
 src[n-1]^=1;assert(!frf_slot_disk_valid(src,n));src[n-1]^=1;
 l->n=65;assert(!frf_slot_disk_valid(src,n));l->n=1;
 assert(frf_slot_disk_valid(src,n));
 assert(frf_disk_address_owned(g,3,5,4096,h.pc,2));
 assert(!frf_disk_address_owned(g,3,5,4096,g[1].addr+8,2));
 assert(!frf_disk_address_owned(g,3,5,4096,g[0].addr,2));
 assert(!frf_disk_address_owned(g,3,5,4096,4094,4));
 uint8_t live[3][0x1008];memset(live,0xCC,sizeof live);
 p=src+FRF_SLOT_HDR_BYTES+h.ctx_bytes+h.cia_bytes+h.aga_bytes+h.chip_bytes;
 for(unsigned i=0;i<3;i++){
  frf_disk_copy_block(live[i],p,g[i].bytes,!!(h.game_mask_lo&(1u<<i)));
  for(unsigned k=0;k<8;k++)assert(live[i][k]==0xCC);
  if(i==1)for(unsigned k=8;k<g[i].bytes;k++)assert(live[i][k]==0xCC);
  else assert(!memcmp(live[i]+8,p+8,g[i].bytes-8));
  p+=g[i].bytes;
 }
 puts("PASS R155B: persistent ABI/PackBits roundtrip, truncation, checksum, malformed LAY3, selective live metadata preservation, owned address spans");
 free(src);free(packed);free(round);
}
