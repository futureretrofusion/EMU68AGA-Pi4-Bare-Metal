#include <assert.h>
#include <stdio.h>
#include "../machine/Emu68/src/frf_xhci/frf_r153b_pad_wake.h"
int main(void){
 const uint64_t hz=54000000u,start=hz;
 unsigned kicks=0;
 uint64_t last=0;
 for(unsigned sec=0;sec<=600;sec++){
    uint64_t now=start+hz*sec;
    unsigned a=frf_pad_wake_action(0,1,0,1,start,now,hz,last);
    assert(a==FRF_WAKE_NONE||a==FRF_WAKE_KICK);
    if(a){last=now;kicks++;}
    assert(!frf_pad_wake_action(1,1,0,2,start,now,hz,0));
    assert(!frf_pad_wake_action(2,1,0,3,start,now,hz,0));
    assert(!frf_pad_wake_action(0,1,1,2,start,now,hz,0));
    assert(!frf_pad_wake_action(0,0,0,2,start,now,hz,0));
 }
 assert(kicks==296);
 uint64_t now=start+600*hz;
 assert(frf_pad_wake_action(0,1,0,2,start,now,hz,0)==FRF_WAKE_RESET_EP);
 assert(frf_pad_wake_action(0,1,0,3,start,now,hz,0)==FRF_WAKE_STOP_EP);
 assert(frf_pad_wake_action(0,1,0,4,start,now,hz,0)==FRF_WAKE_STOP_EP);
 assert(!frf_pad_wake_action(0,1,0,0,start,now,hz,0));
 assert(!frf_pad_wake_action(0,1,0,1,start,now,hz,now-1));
 assert(frf_pad_reenum_delay(4,1)==1&&frf_pad_reenum_delay(5,1)==30&&frf_pad_reenum_delay(255,1)==30);
 assert(!frf_pad_reenum_delay(5,0));
 assert(frf_pad_port_disabled(1)&&!frf_pad_port_disabled(3)&&!frf_pad_port_disabled(0)&&!frf_pad_port_disabled(17));
 assert(frf_pad_port_suspended(7)&&!frf_pad_port_suspended(3)&&!frf_pad_port_suspended(23));
 puts("PASS R153B: ten-minute idle, 296 non-destructive kicks, actual endpoint fault recovery policy, pad-only backoff and USB2 suspend/disable recognition");
}
