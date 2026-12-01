from pathlib import Path
import tempfile,subprocess
root=Path.cwd()
donor=Path('/home/fff2025/Downloads/AGA_STORM_1123_1_REVIEW_ONLY/src/AGA-STORM-1.123-1-src/AGA-STORM/arm/aga_snap.c').read_text()
a=donor.index('static void snap_layout(');b=donor.index('/* ---- lent by agaboot:',a)
pre=r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "machine/arm/frf_snap_lay3.h"
#include "machine/arm/frf_snap_discover.h"
#define snap_lay frf_lay3
#define LAY_MAX FRF_LAY_MAX
#define LAY_MAGIC FRF_LAY_MAGIC
#define SNAP_BASE 8192
#define SNAP_BIG FRF_SNAP_FAST_MAX
#define snap_log(...) ((void)0)
static struct snap_lay lay_now;
static uint32_t mh[]={1},base_s[8192],base_e[8192],cur_s[8192],cur_e[8192];
static uint16_t base_h[8192];
static int mh_n=1,base_n,cn;
static uint32_t low,high;
static struct frf_snap_range base[8192],cur[8192];
static int walk_free(uint32_t h,uint32_t *s,uint32_t *e,int max,uint32_t *lo,uint32_t *hi){
 (void)h;assert(cn<=max);
 if(lo)*lo=low;
 if(hi)*hi=high;
 for(int i=0;i<cn;i++){s[i]=cur[i].addr;e[i]=(uint32_t)frf_snap_end(cur[i]);}
 return cn;
}
'''
post=r'''
static unsigned rng=0x12345678u;
static unsigned rnd(void){rng=rng*1664525u+1013904223u;return rng;}
static void compare(unsigned n,unsigned index,int many){
 low=0x1000000;high=low+0x10000000;
 base_n=n;cn=0;
 for(unsigned i=0;i<n;i++){
    uint32_t a=low+0x4000+i*0x4000;
    base[i]=(struct frf_snap_range){a,0x3000};
    base_s[i]=a;base_e[i]=a+0x3000;
 }
 uint32_t rs[2]={base[index].addr+0xff8,0},rl[2]={0x1008,0};
 unsigned nr=1;
 if(many){nr=2;rs[1]=base[n-1].addr+0xff8;rl[1]=0x1008;}
 for(unsigned i=0;i<n;i++){
   if(i==index||(many&&i==n-1)){
    cur[cn++]=(struct frf_snap_range){base[i].addr,0xff8};
    cur[cn++]=(struct frf_snap_range){base[i].addr+0x2000,0x1000};
   }else cur[cn++]=base[i];
 }
 struct frf_snap_range g[2]={{rs[0],rl[0]},{rs[1],rl[1]}};
 memset(&lay_now,0,sizeof lay_now);
 snap_layout(rs,rl,nr);
 struct frf_lay3 out;
 int ok=frf_lay_build(&out,low,high,base,n,cur,cn,g,nr);
 assert(ok==(lay_now.magic==LAY_MAGIC));
 if(ok){
  assert(out.lower==lay_now.lower&&out.upper==lay_now.upper);
  assert(out.a0==lay_now.a0&&out.aend==lay_now.aend&&out.thr==lay_now.thr);
  assert(out.n==lay_now.n&&out.win0==lay_now.win0&&out.win1==lay_now.win1);
  assert(out.free_below==lay_now.free_below&&out.free_above==lay_now.free_above);
  assert(!memcmp(out.s,lay_now.s,out.n*4)&&!memcmp(out.e,lay_now.e,out.n*4));
 }
}
static uint32_t words[32];
static int rd(uint32_t a,uint32_t *v,void *u){
 (void)u;if(a<0x1000000||a>=0x1000080||(a&3))return 0;
 *v=words[(a-0x1000000)/4];return 1;
}
int main(void){
 for(unsigned n=1;n<=192;n++){
    compare(n,0,0);compare(n,n-1,0);compare(n,rnd()%n,0);
    if(n>1)compare(n,0,1);
 }
 for(unsigned i=0;i<10000;i++){
   unsigned n=rnd()%192+1;compare(n,rnd()%n,0);
 }
 static struct frf_snap_free p,c;
 p.n=c.n=1;p.r[0]=c.r[0]=(struct frf_snap_range){0x1001000,0x1000};
 struct frf_snap_range g={0x1000000,128};
 words[0]=g.addr;words[1]=g.bytes;words[2]=0x70ff4e75;words[3]=0x5748444c;words[4]=0x4f414453;words[10]=0;
 assert(frf_snap_prepared_valid(&p,&c,&g,1,g.addr+8,0,rd,0));
 c.r[0].bytes-=8;assert(!frf_snap_prepared_valid(&p,&c,&g,1,g.addr+8,0,rd,0));c=p;
 words[1]--;assert(!frf_snap_prepared_valid(&p,&c,&g,1,g.addr+8,0,rd,0));words[1]++;
 words[10]=1;assert(!frf_snap_prepared_valid(&p,&c,&g,1,g.addr+8,0,rd,0));words[10]=0;
 words[3]=0;assert(!frf_snap_prepared_valid(&p,&c,&g,1,g.addr+8,0,rd,0));
 puts("PASS R157E: 10767 actual donor snap_layout differential cases; prepared allocation mutation checks");
}
'''
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.c';p.write_text(pre+donor[a:b]+post)
 exe=Path(t)/'test'
 subprocess.run(['gcc','-std=c11','-O2','-Wall','-Wextra','-Werror','-I',str(root),str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
