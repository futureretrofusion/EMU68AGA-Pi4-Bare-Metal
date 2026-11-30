/* Lifecycle modeled on AGA-STORM 1.123-1 states_entry/leave.
 * SPDX-License-Identifier: GPL-2.0-only
 * Owned allocation: no ENV pointer and no arbitrary FreeMem.
 * Native FRF format, upstream PackBits and LAY3 layout algorithm.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../../machine/arm/frf_snap_slot.h"
#include "../../machine/arm/frf_snap_pack.h"
#include "state_lifecycle.h"
#define CTRL (*(volatile UWORD *)0xDFF1F2)
#define KEEP (64UL<<20)
#define CHUNK 32768u
/* Original AGA-STORM 1.123-1 file envelope; native payload is versioned. */
#define STORM_FILE_MAGIC "AGAST001"
#define PACKCAP (CHUNK+CHUNK/128+32)
static UBYTE *mem;
static ULONG count;
static uint32_t imported[4];
static struct frf_snap_range free_chunks[FRF_SNAP_FREE_MAX],holds[FRF_HOLD_MAX];
static size_t held;
static int disk_capable(void){CTRL=0x5CFC;return CTRL==0xA551u;}
static void release_holds(void){while(held){--held;FreeMem((APTR)holds[held].addr,holds[held].bytes);}}
static void value(ULONG v){
 for(int i=7;i>=0;i--){unsigned d=(v>>(4*i))&15;CTRL=(UWORD)(0x5C80|(d&1)|((d&14)<<1));}
}
static void cmd(unsigned c){CTRL=(UWORD)(0x5CA0|(c&1)|((c&6)<<1));}
static UWORD status(void){CTRL=0x5CFD;return CTRL;}
static int kernel(void){return (status()&0xff00u)==0xa500u;}
static int exists(const char *s){BPTR l=Lock((STRPTR)s,ACCESS_READ);if(l){UnLock(l);return 1;}return 0;}
/* Verify the entire file against regenerated encoded bytes, before replacing
   an existing state. No disk write occurs while WHDLoad owns the machine. */
static int stream(BPTR f,const UBYTE *src,ULONG n,UBYTE *pack,UBYTE *check,int verify){
 UBYTE head[12];memcpy(head,STORM_FILE_MAGIC,8);
 head[8]=n>>24;head[9]=n>>16;head[10]=n>>8;head[11]=n;
 if(verify){
   if(Read(f,check,12)!=12||memcmp(head,check,12))return 0;
 }else if(Write(f,head,12)!=12)return 0;
 for(ULONG at=0;at<n;){
   ULONG m=n-at;if(m>CHUNK)m=CHUNK;
   size_t z=frf_snap_pack(src+at,m,pack,PACKCAP);
   if(!z)return 0;
   if(verify){if(Read(f,check,z)!=(LONG)z||memcmp(pack,check,z))return 0;}
   else if(Write(f,pack,z)!=(LONG)z)return 0;
   at+=m;
 }
 return !verify||Read(f,check,1)==0;
}
static int export_slot(unsigned slot,const UBYTE *src){
 struct frf_slot_header h;
 memcpy(&h,src,sizeof h);
 if(!h.dirty||!frf_slot_disk_valid(src,FRF_SLOT_BYTES))return 0;
 char name[32],tmp[40],bak[40];
 sprintf(name,"AGA-STORM-FRF.state%u",slot+1);
 sprintf(tmp,"%s.new",name);sprintf(bak,"%s.bak",name);
 /* Preserve files left by a prior interrupted transaction for recovery. */
 if(exists(tmp)||exists(bak))return 0;
 UBYTE *pack=AllocVec(PACKCAP,MEMF_ANY),*check=AllocVec(PACKCAP,MEMF_ANY);
 int ok=0,created=0,backed=0;
 if(!pack||!check)goto done;
 BPTR f=Open((STRPTR)tmp,MODE_NEWFILE);
 if(!f)goto done;
 created=1;ok=stream(f,src,h.bytes,pack,check,0);Close(f);
 if(ok){f=Open((STRPTR)tmp,MODE_OLDFILE);ok=f&&stream(f,src,h.bytes,pack,check,1);if(f)Close(f);}
 if(!ok)goto done;
 if(exists(name)){backed=Rename((STRPTR)name,(STRPTR)bak)!=0;if(!backed){ok=0;goto done;}}
 ok=Rename((STRPTR)tmp,(STRPTR)name)!=0;
 if(ok){created=0;if(backed)DeleteFile((STRPTR)bak);}
 else if(backed)Rename((STRPTR)bak,(STRPTR)name);
done:
 if(created)DeleteFile((STRPTR)tmp);
 if(pack)FreeVec(pack);
 if(check)FreeVec(check);
 return ok;
}
/* Read the same PackBits stream as upstream. Exact output and EOF,
 * checksums and layout verified before treating a file as an import. */
struct frf_reader {BPTR f;UBYTE *buf;LONG pos,len;};
static int inbyte(struct frf_reader *r){
 if(r->pos==r->len){
    r->len=Read(r->f,r->buf,CHUNK);r->pos=0;
    if(r->len<=0)return r->len<0?-2:-1;
 }
 if(r->len<0)return -2;
 return r->buf[r->pos++];
}
/* A header-only probe may stop inside a run. Full reads must consume
 * exactly the declared decoded bytes and reach a clean EOF. */
static int read_slot(unsigned slot,UBYTE *dst,int head_only){
 char name[32];sprintf(name,"AGA-STORM-FRF.state%u",slot+1);
 BPTR f=Open((STRPTR)name,MODE_OLDFILE);if(!f)return 0;
 UBYTE *buf=AllocVec(CHUNK,MEMF_ANY);
 if(!buf){Close(f);return 0;}
 struct frf_reader r={f,buf,0,0};
 UBYTE h[12];int ok=1;
 for(unsigned k=0;k<12;k++){int c=inbyte(&r);if(c<0){ok=0;break;}h[k]=(UBYTE)c;}
 ULONG n=ok?((ULONG)h[8]<<24)|((ULONG)h[9]<<16)|((ULONG)h[10]<<8)|h[11]:0,i=0;
 if(!ok||memcmp(h,STORM_FILE_MAGIC,8)||n<FRF_SLOT_HDR_BYTES||n>FRF_SLOT_BYTES)ok=0;
 ULONG want=head_only?FRF_SLOT_HDR_BYTES:n;
 while(ok&&i<want){
    int c=inbyte(&r);
    if(c<0||c==128){ok=0;break;}
    unsigned z=c<128?c+1:257-c;
    if(z>n-i){ok=0;break;}
    if(c<128){
      for(unsigned k=0;k<z;k++){
        int b=inbyte(&r);if(b<0){ok=0;break;}
        if(i<want)dst[i++]=(UBYTE)b;
      }
    }else{
      int b=inbyte(&r);if(b<0){ok=0;break;}
      unsigned take=z>want-i?want-i:z;
      memset(dst+i,b,take);i+=take;
    }
 }
 if(ok){
    const struct frf_slot_header *sh=(const struct frf_slot_header*)dst;
    ok=sh->bytes==n&&(head_only?frf_slot_disk_header_valid(dst,want):
            (inbyte(&r)==-1&&frf_slot_disk_valid(dst,n)));
 }
 FreeVec(buf);Close(f);
 if(!ok)*(ULONG*)dst=0;
 return ok;
}
static int slots_low(void){
 UBYTE *head=AllocVec(FRF_SLOT_HDR_BYTES,MEMF_ANY);int low=0;
 if(!head)return 0;
 for(unsigned i=0;i<4&&!low;i++)
   if(read_slot(i,head,1)){
      const struct frf_lay3 *l=(const struct frf_lay3 *)(head+FRF_LAY_OFF);
      low=l->free_above<l->free_below;
   }
 FreeVec(head);return low;
}
static int steer(const struct frf_lay3 *l){
 if(!frf_lay_valid(l))return 0;
 struct ExecBase *eb=*(struct ExecBase **)4;
 struct MemHeader *mh;
 size_t nf=0,nh=0;
 Forbid();
 for(mh=(struct MemHeader*)eb->MemList.lh_Head;mh->mh_Node.ln_Succ;mh=(struct MemHeader*)mh->mh_Node.ln_Succ)
  if(!(mh->mh_Attributes&MEMF_CHIP)&&(ULONG)mh->mh_Lower==l->lower&&(ULONG)mh->mh_Upper==l->upper)break;
 if(!mh->mh_Node.ln_Succ)goto fail;
 for(struct MemChunk *c=mh->mh_First;c;c=c->mc_Next){
  if(nf>=FRF_SNAP_FREE_MAX)goto fail;
  free_chunks[nf++]=(struct frf_snap_range){(ULONG)c,c->mc_Bytes};
 }
 if(!frf_lay_plan(l,free_chunks,nf,holds,&nh))goto fail;
 for(held=0;held<nh;held++){
  if(!AllocAbs(holds[held].bytes,(APTR)holds[held].addr))goto fail;
 }
 if(AvailMem(MEMF_FAST)<KEEP)goto fail;
 Permit();return 1;
fail: release_holds();Permit();return 0;
}
int frf_states_entry(void){
 if(mem||!kernel()||!disk_capable())return 0;
 /* This build disables automatic RTG inference. If a previous helper
    session owns slots, refuse rather than detach another process. */
 if((status()>>4)&7u)return 0;
 count=4;
 while(count&&AvailMem(MEMF_FAST|MEMF_LARGEST)<count*FRF_SLOT_BYTES+KEEP)count--;
 if(!count)return 0;
 /* Prefer low slots on re-entry, keeping the old top allocation window free. */
 int low=slots_low();
 mem=AllocMem(count*FRF_SLOT_BYTES,MEMF_FAST|(low?0:MEMF_REVERSE));
 if(!mem){count=0;return 0;}
 for(ULONG i=0;i<count;i++){
  UBYTE *dst=mem+i*FRF_SLOT_BYTES;*(ULONG*)dst=0;imported[i]=0;
  if(read_slot(i,dst,0))imported[i]=((struct frf_slot_header*)dst)->header_checksum;
 }
 /* Prefer the layout shared by the most valid saves, as upstream does.
    Failed holds are rolled back before trying a different layout. */
 unsigned tried=0;
 for(ULONG attempt=0;attempt<count;attempt++){
   int best=-1;unsigned score=0;
   for(ULONG i=0;i<count;i++)if(imported[i]&&!(tried&(1u<<i))){
     const struct frf_lay3 *l=(const struct frf_lay3*)(mem+i*FRF_SLOT_BYTES+FRF_LAY_OFF);
     unsigned same=0;
     for(ULONG j=0;j<count;j++)if(imported[j]){
       const struct frf_lay3 *m=(const struct frf_lay3*)(mem+j*FRF_SLOT_BYTES+FRF_LAY_OFF);
       if(l->a0==m->a0&&l->aend==m->aend&&l->lower==m->lower&&l->upper==m->upper)same++;
     }
     if(same>score){best=(int)i;score=same;}
   }
   if(best<0)break;
   tried|=1u<<best;
   if(steer((const struct frf_lay3*)(mem+(ULONG)best*FRF_SLOT_BYTES+FRF_LAY_OFF)))break;
 }
 struct ExecBase *eb=*(struct ExecBase **)4;
 Forbid();Disable();
 if((status()>>4)&7u){Enable();Permit();release_holds();FreeMem(mem,count*FRF_SLOT_BYTES);mem=NULL;count=0;return 0;}
 cmd(0);
 for(struct MemHeader *h=(struct MemHeader *)eb->MemList.lh_Head;h->mh_Node.ln_Succ;h=(struct MemHeader*)h->mh_Node.ln_Succ)
   if(!(h->mh_Attributes&MEMF_CHIP)&&(ULONG)h->mh_Lower>=0x01000000UL){value((ULONG)h);cmd(2);}
 value((ULONG)mem);cmd(1);value(FRF_SLOT_BYTES|count);cmd(4);cmd(6);cmd(3);
 UWORD st=0;
 for(ULONG tries=0;tries<200000;tries++){st=status();if((st&0xff00u)!=0xa500u||(st&0x80u)||(st&15u)==1u)break;}
 int ok=(st&0xff00u)==0xa500u&&!(st&0x80u)&&(st&15u)==1u&&((st>>4)&7u)==count;
 if(!ok){
   cmd(5);
   UWORD detached=status();
   Enable();Permit();
   if((detached&0xff00u)==0xa500u&&!((detached>>4)&7u))
       {release_holds();FreeMem(mem,count*FRF_SLOT_BYTES);}
   /* Unknown protocol state: deliberately leak rather than free live slots. */
   mem=NULL;count=0;
   return 0;
 }
 Enable();Permit();
 return count;
}
int frf_states_leave(void){
 if(!mem)return 0;
 /* CPU0 processes custom-register command synchronously; detach before
    exporting/FreeMem. No slot is accessible to OSD once detached. */
 Disable();cmd(0);UWORD st=status();Enable();
 if((st&0xff00u)!=0xa500u||((st>>4)&7u))return 0; /* fail closed; don't free live memory */
 int written=0,requested=0;
 for(ULONG i=0;i<count;i++)if(*(ULONG *)(mem+i*FRF_SLOT_BYTES)==FRF_SLOT_MAGIC&&
     ((struct frf_slot_header *)(mem+i*FRF_SLOT_BYTES))->dirty)
     {requested++;written+=export_slot(i,mem+i*FRF_SLOT_BYTES);}
 release_holds();FreeMem(mem,count*FRF_SLOT_BYTES);mem=NULL;count=0;
 /* Log only after detach/release: never perturb the prelaunch layout. */
 BPTR log=Open((STRPTR)"RAM:AGA-STORM-FRF.log",MODE_NEWFILE);
 if(log){
    char msg[96];sprintf(msg,"AGA-STORM-FRF: %d of %d dirty slots written on game exit.\n",written,requested);
    Write(log,msg,strlen(msg));Close(log);
 }
 return written;
}
