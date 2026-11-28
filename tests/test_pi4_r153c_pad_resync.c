#include <assert.h>
#include <stdio.h>
#include "../machine/Emu68/src/frf_xhci/frf_r153c_pad_resync.h"
int main(void){
 assert(frf_pad_same_receiver(0x2563,0x0575,0x2563,0x0576,0));
 assert(frf_pad_same_receiver(0x2563,0x0576,0x2563,0x0575,0));
 assert(!frf_pad_same_receiver(0x2563,0x0576,0x2563,0x0575,1));
 assert(!frf_pad_same_receiver(0x2563,0x0576,0x2563,0x0577,0));
 assert(!frf_pad_same_receiver(0x2563,0x0576,0x1234,0x0575,0));
 assert(frf_pad_same_receiver(0x057e,0x2009,0x057e,0x2009,0));
 assert(frf_pad_manual_eligible(0,1,0,1));
 assert(!frf_pad_manual_eligible(0,2,0,1));
 assert(!frf_pad_manual_eligible(0,1,1,1));
 assert(!frf_pad_manual_eligible(1,1,0,1));
 assert(!frf_pad_manual_eligible(0,1,0,0));
 puts("PASS R153C: exact receiver identity transition and pad-only reset eligibility");
}
