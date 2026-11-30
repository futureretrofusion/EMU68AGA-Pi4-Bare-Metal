/* OSD-only state setup: read-only Exec list inspection, reserved host pool.
 * SPDX-License-Identifier: GPL-2.0-only
 */
#ifndef FRF_SNAP_AUTO_H
#define FRF_SNAP_AUTO_H
#include "frf_snap_discover.h"
#define FRF_AUTO_RESERVE (40u<<20)
#define FRF_AUTO_KEEP (256u<<20)
#define FRF_AUTO_MARGIN (48u<<20)
#define FRF_AUTO_HISTORY 8u
/* Sample at an OS execution boundary, never assume HVS ownership means
 * Workbench. Kickstart ROM is an additional path for native Workbench. */
static inline int frf_auto_sample_allowed(int desktop,uint32_t pc){
 return desktop||(pc>=0x00f80000u&&pc<0x01000000u);
}
/* The old slave's original allocation must have disappeared before
 * a new game may take its place. Free-list overlap, a replaced allocation
 * header or a missing WHDLoad signature are positive evidence; a failed
 * read alone is never evidence. The caller has validated the free list. */
static inline int frf_auto_binding_gone(const struct frf_snap_free *cur,
 const struct frf_snap_range *manifest,size_t n,uint32_t slave,
 frf_snap_read_fn rd,void *u){
 if(!slave||!n||n>FRF_SNAP_RANGE_MAX||!rd)return 0;
 for(size_t i=0;i<n;i++){
    struct frf_snap_range r=manifest[i];
    if(slave<r.addr+8ull||(uint64_t)slave+12>frf_snap_end(r))continue;
    for(size_t j=0;j<cur->n;j++)
        if(frf_snap_range_overlap(r,cur->r[j]))return 1;
    uint32_t a,b,c;
    if(!rd(r.addr,&a,u)||!rd(r.addr+4,&b,u))return 0;
    if(a!=r.addr||b!=r.bytes)return 1;
    if(!rd(slave,&a,u)||!rd(slave+4,&b,u)||!rd(slave+8,&c,u))return 0;
    return a!=0x70ff4e75u||b!=0x5748444cu||c!=0x4f414453u;
 }
 return 0;
}
static inline int frf_auto_same_manifest(const struct frf_snap_range *a,size_t na,
 const struct frf_snap_range *b,size_t nb){
 if(!na||na!=nb||na>FRF_SNAP_RANGE_MAX)return 0;
 for(size_t i=0;i<na;i++)
    if(a[i].addr!=b[i].addr||a[i].bytes!=b[i].bytes)return 0;
 return 1;
}
/* NDK m68k-amigaos offsetof verified: ExecBase.ChkBase=38,
 * MemList=322, IDNestCnt=294, TDNestCnt=295; MemHeader attr=14,
 * Node type=8. Read all multi-byte values in guest big-endian order. */
static inline unsigned frf_auto_pool_count(uint64_t bytes){
 if(bytes<=FRF_AUTO_KEEP+FRF_AUTO_MARGIN)return 0;
 uint64_t n=(bytes-FRF_AUTO_KEEP-FRF_AUTO_MARGIN)/FRF_AUTO_RESERVE;
 return n>4?4:(unsigned)n;
}
static inline int frf_auto_exec_headers(frf_snap_read_fn rd,void *u,
       uint32_t *hdr,size_t *nh)
{
 uint32_t eb,check,ver,nest,head,tail,prev;
 *nh=0;
 if(!rd(4,&eb,u)||eb<0x100u||eb>0xfffffe00u||(eb&1u)||
    !rd(eb+38,&check,u)||check!=~eb||
    !rd(eb+20,&ver,u)||(ver>>16)<33||(ver>>16)>60||
    !rd(eb+294,&nest,u)||(nest>>16)!=0xffffu||
    !rd(eb+322,&head,u)||!rd(eb+326,&tail,u)||tail||
    !rd(eb+330,&prev,u))return 0;
 uint32_t sentinel=eb+326,last=eb+322;
 for(unsigned i=0;i<64;i++){
    if(head==sentinel)return last==prev&&*nh!=0;
    uint32_t next,back,node,attrs,lo,hi;
    if(!head||head>0xffffffe0u||(head&1u)||
       !rd(head,&next,u)||!rd(head+4,&back,u)||back!=last||
       !rd(head+8,&node,u)||(node>>24)!=10u||
       !rd(head+14,&attrs,u)||!rd(head+20,&lo,u)||!rd(head+24,&hi,u)||
       hi<=lo||next==head)return 0;
    unsigned a=attrs>>16;
    if((a&4u)&&!(a&2u)&&lo>=0x01000000u){
        if(*nh>=FRF_SNAP_HDR_MAX)return 0;
        hdr[(*nh)++]=head;
    }
    last=head;head=next;
 }
 return 0;
}
#endif
