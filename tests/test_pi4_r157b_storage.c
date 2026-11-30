/* Regression: production storage guard + real standalone AGA core.
 * SPDX-License-Identifier: GPL-2.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal.h"
#include "../machine/arm/frf_snap_storage.h"
static uint8_t chip[2u<<20],adf[901120];
static aga_t *aga;
static volatile struct frf_um_shared *frf_um_host;
static unsigned detail;
static void snap_why(unsigned why){detail=why;}
/* Extracted production guard, not a duplicate. */
#include "r157b_guard.inc"
static void expect(unsigned reason,int rc){
 detail=0;assert(snap_storage_reason()==reason);
 assert(snap_storage_guard()==rc);assert(detail==reason);
}
int main(void){
 aga_config_t cfg={0};cfg.render=1;cfg.blit_immediate=1;
 aga=aga_create(chip,sizeof chip,&cfg);assert(aga);
 assert(aga_disk_active(aga)); /* exact old false positive under native flag */
 expect(0,0);
 uint8_t cia=0xff;
 aga_disk_cia_prb(aga,0x77); /* motor on + DF0 selected, no image */
 assert(aga_disk_cia_pra(aga,&cia));assert(!(cia&4));
 aga_custom_wput(aga,DMACON,0x8210);
 aga_custom_wput(aga,DSKLEN,0x8010);aga_custom_wput(aga,DSKLEN,0x8010);
 assert(aga->dsk->dma_active&&aga->dsk->dma_left==16);
 aga_run_cycles(aga,1000);
 assert(aga->dsk->dma_left==16);expect(0,0);
 /* Empty, latched disk controller cannot transfer; core state preserves it. */
 size_t n=aga_state_size();uint8_t *state=malloc(n);assert(state);
 aga_custom_wput(aga,COLOR00,0xabc);
 uint32_t color=aga->color[0];
 assert(aga_state_save(aga,state,n));aga_custom_wput(aga,COLOR00,0x123);
 assert(aga_state_load(aga,state,n)&&aga->color[0]==color);
 assert(aga->dsk->dma_active&&aga->dsk->dma_left==16);
 assert(aga_disk_insert(aga,0,adf,sizeof adf,0)==0);
 expect(FRF_SNAP_FLOPPY_DMA,-6);
 aga_custom_wput(aga,DSKLEN,0);
 expect(FRF_SNAP_FLOPPY_MEDIA,-1);
 aga_disk_eject(aga,0);expect(0,0);
 /* Other drive media also excluded, even with the motor off. */
 assert(aga_disk_insert(aga,1,adf,sizeof adf,1)==0);
 expect(FRF_SNAP_FLOPPY_MEDIA,-1);
 aga_disk_eject(aga,1);
 struct frf_um_shared m={0};frf_um_host=&m;
 m.state=FRF_UM_BUSY;expect(0,0); /* no valid mailbox */
 m.magic=FRF_UM_MAGIC;
 m.state=FRF_UM_IDLE;expect(0,0);
 m.state=FRF_UM_REQ;expect(FRF_SNAP_USB_BUSY,-6);
 m.state=FRF_UM_BUSY;expect(FRF_SNAP_USB_BUSY,-6);
 m.state=FRF_UM_DONE;expect(0,0);
 m.state=FRF_UM_ERROR;expect(0,0);
 frf_um_host=0;expect(0,0);
 free(state);aga_destroy(aga);
 puts("PASS R157B: real standalone empty DF0/latched DMA no longer blocks; actual chipset save/load; inserted media and active DMA rejected; FRUM REQ/BUSY blocked and terminal states allowed");
 return 0;
}
