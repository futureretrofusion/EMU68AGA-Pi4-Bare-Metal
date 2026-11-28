#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "frf_native_usb_input.h"
static uint8_t log_keys[128]; static unsigned n;
void frf_vcia_keyboard_raw(uint8_t raw){assert(n<sizeof log_keys);log_keys[n++]=raw;}
void aga_virtual_mouse_update(int dx,int dy,unsigned b){(void)dx;(void)dy;(void)b;}
void aga_virtual_joy_set(int port,uint16_t joy,int fire){(void)port;(void)joy;(void)fire;}
void aga_virtual_pad_buttons(int port,uint32_t buttons){(void)port;(void)buttons;}
static void report(unsigned mod,unsigned a){uint8_t r[8]={mod,0,a,0,0,0,0,0};frf_native_usb_keyboard_report(r);}
int main(void){
 report(5,0x45);assert(!frf_native_usb_osd_pop());report(0,0);
 frf_native_usb_osd_allow(1);
 report(0,0x45);assert(!frf_native_usb_osd_pop());
 report(5,0x45);assert(frf_native_usb_osd_pop()==FRF_OSD_TOGGLE);
 report(5,0x45);report(1,0x45);report(5,0x45);assert(!frf_native_usb_osd_pop());
 report(0,0);
 frf_native_usb_osd_active(1);unsigned prev=n;
 report(0,0x52);report(0,0);report(0,0x51);report(0,0);
 report(0,0x50);report(0,0);report(0,0x4f);report(0,0);
 report(0,0x28);report(0,0);report(0,0x29);report(0,0);
 assert(n==prev);
 for(unsigned e=FRF_OSD_UP;e<=FRF_OSD_CLOSE;e++)assert(frf_native_usb_osd_pop()==e);
 assert(!frf_native_usb_osd_pop());
 report(0,0x52);frf_native_usb_osd_active(0);report(0,0);
 assert(n==prev);assert(frf_native_usb_osd_pop()==FRF_OSD_UP);
 report(0,4);frf_native_usb_osd_active(1);report(0,0);
 assert(n==prev+2 && log_keys[prev]==0x20 && log_keys[prev+1]==0xa0);
 report(0x50,0x45);assert(frf_native_usb_osd_pop()==FRF_OSD_TOGGLE);report(0,0);
 frf_native_usb_osd_allow(0);report(0,0x29);report(0,0);
 assert(!frf_native_usb_osd_pop());
 report(3,0x44);assert(frf_native_usb_arm_reset_pending==1);assert(frf_native_usb_arm_reset_count==1);
 report(3,0x44);assert(frf_native_usb_arm_reset_count==1);report(0,0);
 report(0,0);report(5,0);unsigned before=n;
 report(5,0x43);assert(frf_native_usb_pad_resync_pending==1);assert(n==before);
 frf_native_usb_pad_resync_pending=0;
 report(5,0x43);assert(!frf_native_usb_pad_resync_pending);
 report(5,0);assert(n==before);
 report(0,0);before=n;report(0,0x43);report(0,0);
 assert(n==before+2&&log_keys[before]==0x59&&log_keys[before+1]==0xd9);
 puts("PASS R150: Ctrl+Alt+F12 left/right, modifier order, edge latch, all navigation, balanced guest keys, RTG gating and reset chord");
}
