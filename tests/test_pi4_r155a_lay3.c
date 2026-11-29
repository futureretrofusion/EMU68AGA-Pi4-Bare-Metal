#include <assert.h>
#include <stdio.h>
#include "../machine/arm/frf_snap_lay3.h"
int main(void){
 uint32_t lo=0x10000000,hi=0x18000000;
 struct frf_snap_range base[]={{lo,0x6000000}},cur[]={{lo,0x5f00000}},game[]={{lo+0x5f00ff8,0xff008}};
 struct frf_lay3 l;
 assert(frf_lay_build(&l,lo,hi,base,1,cur,1,game,1));
 assert(l.free_above<l.free_below);
 struct frf_snap_range free[]={{lo,hi-lo}},holds[255];size_t n;
 assert(frf_lay_plan(&l,free,1,holds,&n)&&n==1);
 assert(holds[0].addr==lo+0x6000000&&holds[0].bytes==0x2000000);
 free[0].bytes=0x5f00000;
 assert(!frf_lay_plan(&l,free,1,holds,&n)&&!n);
 l.n=65;assert(!frf_lay_valid(&l));
 puts("PASS LAY3: top allocation, extra hold, occupied span rejection, malformed header rejection");
}
