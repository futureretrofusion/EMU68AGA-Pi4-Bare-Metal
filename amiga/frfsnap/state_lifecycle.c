/* Lifecycle modeled on AGA-STORM 1.123-1 states_entry/leave.
 * SPDX-License-Identifier: GPL-2.0-only
 * Owned allocation: no ENV pointer and no arbitrary FreeMem.
 * File export uses FRF format, NOT upstream AST1. Cross-run import disabled.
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
#define PACKCAP (CHUNK+CHUNK/128+32)
static UBYTE *mem;
static ULONG count;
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
 UBYTE head[12];memcpy(head,FRF_SNAP_FILE_MAGIC,8);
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
 struct frf_slot_header h,c;
 memcpy(&h,src,sizeof h);c=h;
 if(h.magic!=FRF_SLOT_MAGIC||h.version!=FRF_SLOT_VERSION||
    h.header_checksum!=frf_slot_header_hash(&h)||!frf_slot_layout(&c,FRF_SLOT_BYTES)||
    c.bytes!=h.bytes||c.fast_bytes!=h.fast_bytes||
    h.checksum!=frf_slot_hash(src+FRF_SLOT_HDR_BYTES,h.bytes-FRF_SLOT_HDR_BYTES))return 0;
 char name[32],tmp[40],bak[40];
 sprintf(name,"FRF.state%u",slot+1);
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
 if(pack)FreeVec(pack);if(check)FreeVec(check);
 return ok;
}
int frf_states_entry(void){
 if(mem||!kernel())return 0;
 /* This build disables automatic RTG inference. If a previous helper
    session owns slots, refuse rather than detach another process. */
 if((status()>>4)&7u)return 0;
 count=4;
 while(count&&AvailMem(MEMF_FAST|MEMF_LARGEST)<count*FRF_SLOT_BYTES+KEEP)count--;
 if(!count)return 0;
 mem=AllocMem(count*FRF_SLOT_BYTES,MEMF_FAST|MEMF_REVERSE);
 if(!mem){count=0;return 0;}
 for(ULONG i=0;i<count;i++)*(ULONG *)(mem+i*FRF_SLOT_BYTES)=0;
 struct ExecBase *eb=*(struct ExecBase **)4;
 Forbid();Disable();
 if((status()>>4)&7u){Enable();Permit();FreeMem(mem,count*FRF_SLOT_BYTES);mem=NULL;count=0;return 0;}
 cmd(0);
 for(struct MemHeader *h=(struct MemHeader *)eb->MemList.lh_Head;h->mh_Node.ln_Succ;h=(struct MemHeader*)h->mh_Node.ln_Succ)
   if(!(h->mh_Attributes&MEMF_CHIP)&&(ULONG)h->mh_Lower>=0x01000000UL){value((ULONG)h);cmd(2);}
 value((ULONG)mem);cmd(1);value(FRF_SLOT_BYTES|count);cmd(4);cmd(3);
 UWORD st=0;
 for(ULONG tries=0;tries<200000;tries++){st=status();if((st&0xff00u)!=0xa500u||(st&0x80u)||(st&15u)==1u)break;}
 int ok=(st&0xff00u)==0xa500u&&!(st&0x80u)&&(st&15u)==1u&&((st>>4)&7u)==count;
 if(!ok){
   cmd(5);
   UWORD detached=status();
   Enable();Permit();
   if((detached&0xff00u)==0xa500u&&!((detached>>4)&7u))
       FreeMem(mem,count*FRF_SLOT_BYTES);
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
 int written=0;
 for(ULONG i=0;i<count;i++)if(*(ULONG *)(mem+i*FRF_SLOT_BYTES)==FRF_SLOT_MAGIC)
     written+=export_slot(i,mem+i*FRF_SLOT_BYTES);
 FreeMem(mem,count*FRF_SLOT_BYTES);mem=NULL;count=0;
 return written;
}
