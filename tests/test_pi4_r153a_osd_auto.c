#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../machine/arm/frf_snap_auto.h"
#define BASE 0x1000000u
#define EB 0x1002u
#define MH 0x2002u
static uint8_t chip[0x10000],ram[0x40000];
static struct frf_snap_free baseline,cur;
static int mapped(uint32_t a,uint32_t n,void *u){
 (void)u;return a>=BASE&&n&&(uint64_t)a+n<=BASE+sizeof ram;
}
static uint8_t *ptr(uint32_t a){
 if(a<sizeof chip-3)return chip+a;
 if(mapped(a,4,0))return ram+(a-BASE);
 return 0;
}
static int rd(uint32_t a,uint32_t *v,void *u){
 (void)u;uint8_t *p=ptr(a);if(!p||(a&1))return 0;
 *v=(uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];return 1;
}
static void wr(uint32_t a,uint32_t v){uint8_t *p=ptr(a);assert(p);for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(24-i*8));}
static void chunk(uint32_t a,uint32_t next,uint32_t bytes){wr(a,next);wr(a+4,bytes);}
int main(void){
 assert(!frf_auto_pool_count(256ull<<20));
 assert(frf_auto_sample_allowed(0,0xf80000)&&frf_auto_sample_allowed(1,0x1000000));
 assert(!frf_auto_sample_allowed(0,0x1000000)&&!frf_auto_sample_allowed(0,0xf7fffeu));
 assert(frf_auto_pool_count(344ull<<20)==1);
 assert(frf_auto_pool_count(384ull<<20)==2);
 assert(frf_auto_pool_count(1024ull<<20)==4);
 uint32_t h[8];size_t nh;
 uint32_t lo=BASE+0x1000,hi=BASE+0x30000;
 wr(4,EB);wr(EB+38,~EB);wr(EB+20,47u<<16);wr(EB+294,0xffff0000u);
 wr(EB+322,MH);wr(EB+326,0);wr(EB+330,MH);
 wr(MH,EB+326);wr(MH+4,EB+322);wr(MH+8,10u<<24);
 wr(MH+14,4u<<16);wr(MH+16,lo);wr(MH+20,lo);wr(MH+24,hi);
 chunk(lo,0,hi-lo);
 assert(frf_auto_exec_headers(rd,0,h,&nh)&&nh==1&&h[0]==MH);
 assert(frf_snap_walk_headers(h,nh,rd,mapped,0,&baseline));
 assert(baseline.n==1&&baseline.r[0].addr==lo);
 wr(EB+38,0);assert(!frf_auto_exec_headers(rd,0,h,&nh));wr(EB+38,~EB);
 wr(EB+294,0xff000000u);assert(!frf_auto_exec_headers(rd,0,h,&nh));wr(EB+294,0xffff0000u);
 wr(MH+4,MH);assert(!frf_auto_exec_headers(rd,0,h,&nh));wr(MH+4,EB+322);
 wr(MH,MH);assert(!frf_auto_exec_headers(rd,0,h,&nh));wr(MH,EB+326);
 wr(MH+8,0);assert(!frf_auto_exec_headers(rd,0,h,&nh));wr(MH+8,10u<<24);
 assert(frf_auto_exec_headers(rd,0,h,&nh));
 uint32_t g=BASE+0x1ff8,ge=BASE+0x4000,slave=g+8;
 chunk(lo,ge,g-lo);chunk(ge,0,hi-ge);chunk(g,g,ge-g);
 wr(slave,0x70ff4e75u);wr(slave+4,0x5748444cu);wr(slave+8,0x4f414453u);
 wr(slave+16,0x1c0000u);wr(slave+32,0);
 assert(frf_snap_walk_headers(h,nh,rd,mapped,0,&cur));
 struct frf_snap_range game[64];size_t n;uint32_t sl,ex,total;
 assert(frf_snap_discover(&baseline,&cur,0,0,rd,mapped,0,game,&n,&sl,&ex,&total));
 assert(n==1&&sl==slave&&game[0].addr==g&&total==ge-g);
 chunk(lo,0,hi-lo);
 assert(frf_snap_walk_headers(h,nh,rd,mapped,0,&cur));
 assert(!frf_snap_discover(&baseline,&cur,0,0,rd,mapped,0,game,&n,&sl,&ex,&total));
 puts("PASS R153A: private pool sizing, packed ExecBase/MemHeader read-only discovery, malformed lists and nested OS rejection, pre-game baseline to slave allocation and quit");
 return 0;
}
