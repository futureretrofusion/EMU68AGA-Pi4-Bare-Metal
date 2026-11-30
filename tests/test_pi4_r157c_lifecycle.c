/* Host integration of production automatic game lifecycle (synthetic Exec RAM). */
#define main old_auto_test
#include "test_pi4_r153a_osd_auto.c"
#undef main
#include <stdint.h>
#include "frf_snap_status.h"
static unsigned snap_auto_desktop,snap_auto_bound,snap_auto_history_n,snap_auto_next;
static uint32_t snap_auto_header[FRF_SNAP_HDR_MAX];
static size_t snap_auto_nheaders,snap_auto_manifest_n,snap_game_count;
static struct frf_snap_free snap_auto_history[FRF_AUTO_HISTORY],snap_baseline,snap_current;
static struct frf_snap_range snap_auto_manifest[FRF_SNAP_RANGE_MAX],snap_game[FRF_SNAP_RANGE_MAX];
static uint32_t snap_auto_slave,snap_auto_exp,snap_game_chip_bytes,snap_read_page;
static unsigned snap_slots=4,snap_imported,snap_used,snap_session,snap_status,snap_scan_calls,frf_snap_pool_count=4,detail;
static uint64_t snap_scan_deadline;
static uint32_t slot_headers[4];
static uint64_t cntvct(void){return 0;}
static uint64_t cntfrq(void){return 1000000;}
static int snap_auto_active(void){return 1;}
static unsigned frf_snap_slot_count(void){return snap_slots;}
static void snap_why(unsigned x){detail=x;}
static void aga_diag_log(const char *s){(void)s;}
#define kprintf(...) ((void)0)
#define snap_read rd
#define snap_map mapped
#define snap_bounds mapped
static uint8_t *snap_slot_ptr(unsigned i){return (uint8_t*)&slot_headers[i];}
#include "r157c_lifecycle.inc"
static uint32_t lo=BASE+0x1000,hi=BASE+0x30000;
static uint32_t ga=BASE+0x1ff8,gea=BASE+0x4000,gb=BASE+0x5ff8,geb=BASE+0x8000;
static void init_exec(void){
 memset(chip,0,sizeof chip);memset(ram,0,sizeof ram);
 wr(4,EB);wr(EB+38,~EB);wr(EB+20,47u<<16);wr(EB+294,0xffff0000u);
 wr(EB+322,MH);wr(EB+326,0);wr(EB+330,MH);
 wr(MH,EB+326);wr(MH+4,EB+322);wr(MH+8,10u<<24);
 wr(MH+14,4u<<16);wr(MH+16,lo);wr(MH+20,lo);wr(MH+24,hi);
 chunk(lo,0,hi-lo);
 snap_auto_nheaders=0;snap_auto_history_n=0;snap_auto_bound=0;
 snap_auto_desktop=1;snap_auto_sample(0x00f80000);
 assert(snap_auto_history_n==1&&snap_auto_nheaders==1);
}
static void game(uint32_t g,uint32_t ge){
 chunk(lo,ge,g-lo);chunk(ge,0,hi-ge);chunk(g,g,ge-g);
 wr(g+8,0x70ff4e75u);wr(g+12,0x5748444cu);wr(g+16,0x4f414453u);
 wr(g+24,0x1c0000u);wr(g+40,0);
}
static void bind_game(uint32_t g){
 size_t n;uint32_t sl,ex,total;
 assert(snap_auto_discover(&n,&sl,&ex,&total,1));
 assert(sl==g+8&&n==1);
 snap_auto_manifest_n=n;snap_auto_slave=sl;snap_auto_exp=ex;
 memcpy(snap_auto_manifest,snap_game,n*sizeof snap_game[0]);
 snap_auto_bound=1;snap_used=15;
}
int main(void){
 size_t n;uint32_t sl,ex,total;
 init_exec();game(ga,gea);bind_game(ga);
 unsigned session=snap_session;
 assert(snap_auto_discover(&n,&sl,&ex,&total,0)&&sl==ga+8);
 assert(snap_used==15&&snap_session==session);
 /* A->B before any desktop sample. Load refuses before rebinding. */
 game(gb,geb);snap_auto_desktop=0;
 assert(!snap_auto_discover(&n,&sl,&ex,&total,0));
 assert(detail==13&&!snap_used&&!snap_auto_bound&&snap_session==session+1);
 bind_game(gb);assert(snap_auto_slave==gb+8);
 /* B->A with no OS sample: save path independently recovers. */
 game(ga,gea);session=snap_session;
 assert(snap_auto_discover(&n,&sl,&ex,&total,1)&&sl==ga+8);
 assert(!snap_used&&!snap_auto_bound&&snap_session==session+1);
 bind_game(ga);
 /* Missed HVS desktop event: validated Exec list sees freed slave. */
 snap_auto_desktop=0;chunk(lo,0,hi-lo);session=snap_session;
 snap_auto_sample(BASE+0x100);
 assert(!snap_auto_bound&&!snap_used&&snap_session==session+1);
 assert(snap_auto_history_n==1);
 game(gb,geb);bind_game(gb);
 /* Valid old allocation, changed manifest: do not treat it as a quit. */
 snap_auto_manifest[0].bytes+=4096;
 /* Restore actual old allocation header as recorded, without changing free list:
    overlap with free list is evidence; instead use a mismatched secondary range. */
 snap_auto_manifest[0]=snap_game[0];
 snap_auto_manifest[1]=(struct frf_snap_range){BASE+0x10000,0x1000};
 snap_auto_manifest_n=2;session=snap_session;
 assert(!snap_auto_discover(&n,&sl,&ex,&total,1));
 assert(snap_auto_bound&&snap_used==15&&snap_session==session);
 puts("PASS R157C: production A->B->A rapid save/load session handoff; stale load refused; desktop event missed; prelaunch baseline retained; live manifest mismatch fails closed");
 return 0;
}
