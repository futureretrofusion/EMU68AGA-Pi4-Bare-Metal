from pathlib import Path
import subprocess,tempfile
root=Path.cwd()
src=(root/'amiga/frfsnap/state_lifecycle.c').read_text()
start=src.index('static int exists(');end=src.index('static int slots_low(',start)
io=src[start:end]
pre=r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
#include "machine/arm/frf_snap_slot.h"
#include "machine/arm/frf_snap_pack.h"
typedef unsigned char UBYTE;
typedef uint32_t ULONG;
typedef int32_t LONG;
typedef FILE* BPTR;
typedef char* STRPTR;
#define ACCESS_READ 0
#define MODE_NEWFILE "wb"
#define MODE_OLDFILE "rb"
#define MEMF_ANY 0
#define Open fopen
#define Close fclose
#define Lock(p,m) fopen(p,"rb")
#define UnLock fclose
#define AllocVec(n,flags) malloc(n)
#define FreeVec free
#define DeleteFile remove
static int Rename(const char *a,const char *b){return !rename(a,b);}
#define CHUNK 32768u
#define PACKCAP (CHUNK+CHUNK/128+32)
#define STORM_FILE_MAGIC "AGAST001"
static LONG Read(BPTR f,void *p,LONG n){size_t k=fread(p,1,n,f);return ferror(f)?-1:(LONG)k;}
static LONG Write(BPTR f,const void *p,LONG n){return fwrite(p,1,n,f);}
'''
post=r'''
static size_t init(uint8_t *src,unsigned tag){
 struct frf_slot_header h={0};
 h.magic=FRF_SLOT_MAGIC;h.version=FRF_SLOT_VERSION;h.session=tag;h.dirty=1;
 h.slave=h.pc=0x1001000;h.ctx_bytes=256;h.cia_bytes=96;h.aga_bytes=2048;h.chip_bytes=4096;
 h.nranges=1;h.ranges[0]=(struct frf_snap_range){0x1000ff8,0x1008};h.game_mask_lo=1;
 assert(frf_slot_layout(&h,FRF_SLOT_BYTES));
 memset(src,0,h.bytes);
 memset(src+FRF_SLOT_HDR_BYTES,tag,h.bytes-FRF_SLOT_HDR_BYTES);
 struct frf_lay3 *l=(void*)(src+FRF_LAY_OFF);
 l->magic=FRF_LAY_MAGIC;l->lower=0x1000000;l->upper=0x1020000;l->a0=0x1000ff8;l->aend=0x1002000;
 l->thr=0x1008;l->win0=l->lower;l->win1=l->aend;l->n=1;l->s[0]=l->lower;l->e[0]=l->aend;
 l->free_above=l->upper-l->aend;
 assert(frf_lay_valid(l));
 h.layout_checksum=frf_slot_hash((uint8_t*)l,sizeof *l);
 h.checksum=frf_slot_hash(src+FRF_SLOT_HDR_BYTES,h.bytes-FRF_SLOT_HDR_BYTES);
 h.header_checksum=frf_slot_header_hash(&h);memcpy(src,&h,sizeof h);
 assert(frf_slot_disk_valid(src,h.bytes));return h.bytes;
}
int main(void){
 uint8_t *a=calloc(1,FRF_SLOT_BYTES),*b=calloc(1,FRF_SLOT_BYTES),*r=calloc(1,FRF_SLOT_BYTES);
 assert(a&&b&&r);
 size_t n=init(a,0x41),m=init(b,0x42);
 assert(!mkdir("gameA",0700)&&!mkdir("gameB",0700));
 assert(!chdir("gameA"));
 for(unsigned i=0;i<4;i++)assert(export_slot(i,a));
 assert(read_slot(0,r,0)&&!memcmp(a,r,n));
 assert(!chdir("../gameB"));
 for(unsigned i=0;i<4;i++)assert(!read_slot(i,r,0));
 assert(export_slot(0,b)&&read_slot(0,r,0)&&!memcmp(b,r,m));
 assert(!chdir("../gameA"));
 for(unsigned i=0;i<4;i++)assert(read_slot(i,r,0)&&!memcmp(a,r,n));
 assert(read_slot(0,r,1)&&!memcmp(a,r,FRF_SLOT_HDR_BYTES));
 /* Never export a clean imported slot. */
 struct frf_slot_header *h=(void*)b;h->dirty=0;h->header_checksum=frf_slot_header_hash(h);
 assert(!export_slot(0,b)&&read_slot(0,r,0)&&!memcmp(a,r,n));
 h->dirty=1;h->header_checksum=frf_slot_header_hash(h);
 FILE *f=fopen("AGA-STORM-FRF.state1.new","wb");assert(f);fclose(f);
 assert(!export_slot(0,b)&&read_slot(0,r,0)&&!memcmp(a,r,n));
 assert(!remove("AGA-STORM-FRF.state1.new"));
 assert(export_slot(0,b)&&read_slot(0,r,0)&&!memcmp(b,r,m));
 f=fopen("AGA-STORM-FRF.state1","ab");assert(f);fputc(1,f);fclose(f);
 assert(!read_slot(0,r,0));
 assert(!chdir("../gameB")&&read_slot(0,r,0)&&!memcmp(b,r,m));
 puts("PASS R157D: production per-directory file I/O, four slots, original AGAST001 envelope, A/B isolation, reload, clean slot skip, interrupted replacement guard, trailing-data rejection");
 free(a);free(b);free(r);return 0;
}
'''
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.c';p.write_text(pre+io+post)
 exe=Path(t)/'test'
 subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-O2','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],cwd=t,check=True)
