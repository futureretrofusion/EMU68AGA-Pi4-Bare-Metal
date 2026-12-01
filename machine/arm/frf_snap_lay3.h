/* Adapted from AGA-STORM 1.123-1 arm/aga_snap.c and state.c.
 * SPDX-License-Identifier: GPL-2.0-only
 * Pure checked layout / allocation plan; no guest dereference. */
#ifndef FRF_SNAP_LAY3_H
#define FRF_SNAP_LAY3_H
#include "frf_snap_ranges.h"
#define FRF_LAY_OFF 3072u
#define FRF_LAY_MAGIC 0x4c415933u
#define FRF_LAY_MAX 64u
#define FRF_HOLD_MAX 255u
struct frf_lay3 {uint32_t magic,lower,upper,a0,aend,thr,n,s[64],e[64],free_below,free_above,win0,win1;};
static inline uint32_t frf_lay_min(uint32_t a,uint32_t b){return a<b?a:b;}
static inline uint32_t frf_lay_max(uint32_t a,uint32_t b){return a>b?a:b;}
static inline int frf_lay_valid(const struct frf_lay3 *l){
 if(l->magic!=FRF_LAY_MAGIC||l->lower<0x01000000||l->upper>0xf2000000||
    l->lower>=l->upper||l->a0>=l->aend||l->win0<l->lower||l->win0>l->a0||
    l->win1<l->aend||l->win1>l->upper||!l->thr||l->thr>=FRF_SNAP_FAST_MAX||
    !l->n||l->n>64||((l->lower|l->upper|l->win0|l->win1|l->a0|l->aend|l->thr)&7)||
    (uint64_t)l->free_below+l->free_above>l->upper-l->lower)return 0;
 for(unsigned i=0;i<l->n;i++)
  if(l->s[i]<l->win0||l->e[i]>l->win1||l->s[i]>=l->e[i]||
     ((l->s[i]|l->e[i])&7)||(i&&l->s[i]<l->e[i-1]))return 0;
 return 1;
}
static inline int frf_lay_build(struct frf_lay3 *l,uint32_t lo,uint32_t hi,
 const struct frf_snap_range *base,size_t nb,const struct frf_snap_range *cur,size_t nc,
 const struct frf_snap_range *game,size_t ng){
 *l=(struct frf_lay3){0};
 if(!ng||lo>=hi||!frf_snap_list_valid(base,nb,FRF_SNAP_FREE_MAX)||
    !frf_snap_list_valid(cur,nc,FRF_SNAP_FREE_MAX)||!frf_snap_list_valid(game,ng,64))return 0;
 l->lower=lo;l->upper=hi;l->a0=game[0].addr;l->aend=(uint32_t)frf_snap_end(game[ng-1]);l->thr=UINT32_MAX;
 for(size_t i=0;i<ng;i++){
  if(game[i].addr<lo||frf_snap_end(game[i])>hi)return 0;
  l->thr=frf_lay_min(l->thr,game[i].bytes);
 }
 /* Include large reservations excluded from the captured manifest. */
 size_t j=0;
 for(size_t i=0;i<nb;i++){
  uint32_t a=base[i].addr,b=(uint32_t)frf_snap_end(base[i]);
  if(a<lo||b>hi)continue;
  while(j<nc&&frf_snap_end(cur[j])<=a)j++;
  for(size_t k=j;k<=nc&&a<b;k++){
   uint32_t e=k<nc?frf_lay_min(cur[k].addr,b):b;
   if(e>a&&e-a>=FRF_SNAP_FAST_MAX){l->a0=frf_lay_min(l->a0,a);l->aend=frf_lay_max(l->aend,e);}
   if(k==nc||cur[k].addr>=b)break;
   if(frf_snap_end(cur[k])>a)a=(uint32_t)frf_snap_end(cur[k]);
  }
 }
 for(size_t i=0;i<nb;i++){
  uint32_t a=base[i].addr,b=(uint32_t)frf_snap_end(base[i]);
  if(a<lo||b>hi)continue;
  if(a<l->a0)l->free_below+=frf_lay_min(b,l->a0)-a;
  if(b>l->aend)l->free_above+=b-frf_lay_max(a,l->aend);
 }
 int top=l->free_above<l->free_below;
 l->win0=top?l->a0:lo;l->win1=top?hi:l->aend;
 /* AGA-STORM 1.123-1 snap_layout: keep the 64 chunks nearest
  * the game, trim the outer edge, and refuse only if the game itself
  * no longer fits. The free list is sorted across headers. */
 if(top){
  for(size_t i=0;i<nb;i++){
   uint32_t a=frf_lay_max(base[i].addr,l->win0),b=frf_lay_min((uint32_t)frf_snap_end(base[i]),l->win1);
   if(a>=b)continue;
   if(l->n==FRF_LAY_MAX){l->win1=a;break;}
   l->s[l->n]=a;l->e[l->n++]=b;
  }
 }else{
  for(size_t i=nb;i>0;i--){
   uint32_t a=frf_lay_max(base[i-1].addr,l->win0),b=frf_lay_min((uint32_t)frf_snap_end(base[i-1]),l->win1);
   if(a>=b)continue;
   if(l->n==FRF_LAY_MAX){l->win0=b;break;}
   l->s[l->n]=a;l->e[l->n++]=b;
  }
  for(unsigned i=0;i<l->n/2;i++){
   unsigned j=l->n-1-i;
   uint32_t t=l->s[i];l->s[i]=l->s[j];l->s[j]=t;
   t=l->e[i];l->e[i]=l->e[j];l->e[j]=t;
  }
 }
 if(l->win1<l->aend||l->win0>l->a0)return 0;
 l->magic=FRF_LAY_MAGIC;
 if(!frf_lay_valid(l)){l->magic=0;return 0;}
 return 1;
}
static inline int frf_hold_add(struct frf_snap_range *h,size_t *n,uint32_t a,uint32_t b){
 if(a>=b)return 1;
 if(*n>=FRF_HOLD_MAX)return 0;
 h[(*n)++]=(struct frf_snap_range){a,b-a};return 1;
}
/* Plan only currently free intervals. Fail before any AllocAbs if a required
 * chunk is occupied or too many holds would be needed. */
static inline int frf_lay_plan(const struct frf_lay3 *l,const struct frf_snap_range *f,size_t nf,
 struct frf_snap_range *h,size_t *nh){
 *nh=0;
 if(!frf_lay_valid(l)||!frf_snap_list_valid(f,nf,FRF_SNAP_FREE_MAX))return 0;
 size_t j=0;int top=l->free_above<l->free_below;
 for(unsigned i=0;i<l->n;i++){
  while(j<nf&&frf_snap_end(f[j])<=l->s[i])j++;
  if(j==nf||f[j].addr>l->s[i]||frf_snap_end(f[j])<l->e[i])return 0;
 }
 for(size_t i=0;i<nf;i++){
  uint32_t a=f[i].addr,b=(uint32_t)frf_snap_end(f[i]);
  if(a<l->lower||b>l->upper||((a|b)&7))goto fail;
  if(!top&&a<l->win0){uint32_t e=frf_lay_min(b,l->win0);if(e-a>=l->thr&&!frf_hold_add(h,nh,a,e))goto fail;}
  uint32_t s=frf_lay_max(a,l->win0),e=frf_lay_min(b,l->win1);
  for(unsigned k=0;k<l->n&&s<e;k++){
   if(l->e[k]<=s)continue;
   if(l->s[k]>=e)break;
   if(!frf_hold_add(h,nh,s,frf_lay_min(e,l->s[k])))goto fail;
   s=frf_lay_max(s,l->e[k]);
  }
  if(!frf_hold_add(h,nh,s,e))goto fail;
  if(top&&b>l->win1){uint32_t a2=frf_lay_max(a,l->win1);if(b-a2>=l->thr&&!frf_hold_add(h,nh,a2,b))goto fail;}
 }
 return 1;
fail:*nh=0;return 0;
}
#endif
