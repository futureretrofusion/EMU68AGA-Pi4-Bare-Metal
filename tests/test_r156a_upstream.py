from pathlib import Path
import subprocess,tempfile
root=Path.cwd()
up=Path('/home/fff2025/Downloads/AGA_STORM_1123_1_REVIEW_ONLY/src/AGA-STORM-1.123-1-src/AGA-STORM/tools/agaboot/state.c')
u=up.read_text()
io=u[u.index('#define IOB 65536'):u.index('/* ---- layout:')]
v=(root/'machine/Emu68/src/aarch64/vectors.c').read_text()
diag=v[v.index('static unsigned frf_agaboot_sel,frf_agaboot_remaining;'):v.index('#endif\nstatic int frf_pi4_agaboot_picture_write')]
pre=r'''
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "machine/arm/frf_snap_slot.h"
#include "machine/arm/frf_snap_pack.h"
#include "machine/arm/frf_snap_vcia.h"
unsigned frf_snap_pool_count;
typedef unsigned char UBYTE;
typedef uint32_t ULONG;
typedef int32_t LONG;
typedef FILE* BPTR;
typedef char* STRPTR;
#define FILE_MAGIC "AGAST001"
#define H_MAGIC 0
#define MODE_NEWFILE "wb"
#define MODE_OLDFILE "rb"
#define MEMF_ANY 0
#define Open fopen
#define Close fclose
#define AllocVec(n,flags) malloc(n)
#define FreeVec free
#define DeleteFile remove
#define Rename(a,b) (!rename(a,b))
static LONG Read(BPTR f,void *p,LONG n){return fread(p,1,n,f);}
static LONG Write(BPTR f,const void *p,LONG n){return fwrite(p,1,n,f);}
static void be(uint8_t *p,uint32_t v){p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;}
'''
post=r'''
int main(void){
 uint64_t x=0;
 unsigned selectors[]={147,148,0x1803,0x1804,0x1807};
 unsigned expected[]={4,4,1123001,1,128};
 for(unsigned i=0;i<5;i++){
  assert(frf_agaboot_diag_select(0xdff1e8,2,selectors[i]));
  assert(frf_agaboot_diag_read(0xdff1ea,2,&x));
  if(i<3){uint64_t y;assert(frf_agaboot_diag_read(0xdff1ea,2,&y));x=(x<<16)|y;}
  assert(x==expected[i]);assert(!frf_agaboot_diag_read(0xdff1ea,2,&x));
 }
 assert(!frf_agaboot_diag_select(0xdff1e8,2,0x1234));
 frf_snap_pool_count=4;assert(frf_agaboot_diag_select(0xdff1e8,2,0x1807));
 assert(frf_agaboot_diag_read(0xdff1ea,2,&x)&&x==0);
 struct frf_vcia_snapshot c={0};c.freq=54000000;c.wait_ack=1;c.qcount=4;
 c.queue[0]=0x63;c.queue[1]=0xe3;
 assert(frf_vcia_snapshot_valid(&c,c.freq));
 c.ack_active=1;c.ack_elapsed=c.freq;assert(frf_vcia_snapshot_valid(&c,c.freq));
 c.tx_active=1;assert(!frf_vcia_snapshot_valid(&c,c.freq));c.tx_active=0;
 c.wait_ack=0;assert(!frf_vcia_snapshot_valid(&c,c.freq));c.wait_ack=1;
 c.qcount=64;assert(!frf_vcia_snapshot_valid(&c,c.freq));c.qcount=4;
 c.ack_elapsed=c.freq+1;assert(!frf_vcia_snapshot_valid(&c,c.freq));
 const size_t n=4096+2*1024*1024+257;
 uint8_t *src=malloc(n),*dst=malloc(n),*packed=malloc(n+n/128+32);assert(src&&dst&&packed);
 for(size_t i=0;i<n;i++)src[i]=(i%1000<500)?0:(uint8_t)(i*23);
 be(src,FRF_SLOT_MAGIC);be(src+4,7);be(src+8,1);be(src+12,FRF_SLOT_VERSION);
 be(src+16,1);be(src+20,0);be(src+24,n);
 be(src+3072,FRF_LAY_MAGIC);
 assert(write_state("AGA-STORM.state1",src,n));
 FILE *f=fopen("AGA-STORM.state1","rb");assert(f);
 uint8_t h[12];assert(fread(h,1,12,f)==12&&!memcmp(h,"AGAST001",8)&&frf_disk_be32(h+8)==n);
 size_t z=fread(packed,1,n+n/128+32,f);fclose(f);
 assert(frf_snap_unpack(packed,z,dst,n)&&!memcmp(src,dst,n));
 memset(dst,0,n);assert(read_state("AGA-STORM.state1",dst,n)&&!memcmp(src,dst,n));
 assert(frf_disk_be32(dst)==FRF_SLOT_MAGIC&&frf_disk_be32(dst+16)==1&&frf_disk_be32(dst+24)==n);
 assert(frf_disk_be32(dst+3072)==FRF_LAY_MAGIC);
 size_t zz=frf_snap_pack(src,n,packed,n+n/128+32);assert(zz);
 f=fopen("native.state","wb");assert(f);fwrite(h,1,12,f);fwrite(packed,1,zz,f);fclose(f);
 assert(read_state("native.state",dst,n)&&!memcmp(src,dst,n));
 f=fopen("truncated.state","wb");assert(f);fwrite(h,1,12,f);fwrite(packed,1,zz-1,f);fclose(f);
 assert(!read_state("truncated.state",dst,n));
 free(src);free(dst);free(packed);
 puts("PASS R156A original state.c file writer/reader (actual extracted functions), native PackBits interoperability, big-endian AST1/LAY3 fields, capability register sequence, bounded CIA in-flight keyboard state");
}
'''
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.c';p.write_text(pre+io+diag+post)
 exe=Path(t)/'test'
 subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-O2','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],cwd=t,check=True)
