#include <assert.h>
#include <stdio.h>
#include "../machine/Emu68/src/frf_xhci/frf_r154b_pairing.h"
int main(void){
 struct frf_pairing_guard g={0};
 uint64_t hz=1000;
 frf_pairing_edge(&g,1000,hz,1);
 assert(!frf_pairing_service(&g,3999,1));
 assert(frf_pairing_service(&g,4000,1));
 frf_pairing_reset(&g,4000,hz);
 for(unsigned t=5000;t<14000;t+=1000){
   frf_pairing_edge(&g,t,hz,0);
   assert(frf_pairing_service(&g,t,0));
   frf_pairing_edge(&g,t,hz,1);
   assert(!frf_pairing_service(&g,t,1));
 }
 assert(!frf_pairing_service(&g,15999,1));
 assert(frf_pairing_service(&g,16000,1));
 frf_pairing_reset(&g,16000,hz);
 frf_pairing_edge(&g,17000,hz,1);
 assert(!frf_pairing_service(&g,25999,1));
 assert(frf_pairing_service(&g,26000,1));
 puts("PASS R154B pairing: quiet-link interval, detach bypass, reset cooldown not erased by repeated connection changes");
}
