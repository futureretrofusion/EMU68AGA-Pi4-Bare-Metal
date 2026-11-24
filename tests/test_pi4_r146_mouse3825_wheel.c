/* R146-M3825: real Studio Main USB OPTICAL MOUSE 0000:3825, 66-byte
 * HID descriptor with Report ID 1, packed signed 12-bit X/Y and
 * signed 8-bit wheel. Regression is on the ACTUAL native parser; this
 * is not hardware-verified Pi4 USB enumeration.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "frf_native_usb_input.h"
static uint8_t keyq[256];
static unsigned nkeys,moves,buttons;
static int dx,dy;
void frf_vcia_keyboard_raw(uint8_t k){if(nkeys>=sizeof keyq)abort();keyq[nkeys++]=k;}
void aga_virtual_mouse_update(int x,int y,unsigned b){dx=x;dy=y;buttons=b;moves++;}
void aga_virtual_joy_set(int p,uint16_t d,int f){(void)p;(void)d;(void)f;}
void aga_virtual_pad_buttons(int p,uint32_t b){(void)p;(void)b;}
static void must(int ok,const char *why){if(!ok){fprintf(stderr,"FAIL M3825 %s\n",why);exit(2);}}
static const uint8_t optical_3825[66]={
    0x05u, 0x01u, 0x09u, 0x02u, 0xa1u, 0x01u, 0x85u, 0x01u, 0x09u, 0x01u, 0xa1u, 0x00u,
    0x05u, 0x09u, 0x19u, 0x01u, 0x29u, 0x03u, 0x15u, 0x00u, 0x25u, 0x01u, 0x95u, 0x03u,
    0x75u, 0x01u, 0x81u, 0x02u, 0x95u, 0x01u, 0x75u, 0x05u, 0x81u, 0x01u, 0x05u, 0x01u,
    0x09u, 0x30u, 0x09u, 0x31u, 0x16u, 0x00u, 0xf8u, 0x26u, 0xffu, 0x07u, 0x75u, 0x0cu,
    0x95u, 0x02u, 0x81u, 0x06u, 0x09u, 0x38u, 0x15u, 0x81u, 0x25u, 0x7fu, 0x75u, 0x08u,
    0x95u, 0x01u, 0x81u, 0x06u, 0xc0u, 0xc0u
};
int main(void){
 uint8_t changed[sizeof optical_3825];
 memcpy(changed,optical_3825,sizeof changed);
 changed[47]^=1;
 must(!frf_native_usb_mouse_3825_report_ready_for(0,0x03f0u,0x4d41u,
      optical_3825,sizeof optical_3825),"HP must remain boot mode");
 must(!frf_native_usb_mouse_3825_report_ready_for(0,0u,0x3824u,
      optical_3825,sizeof optical_3825),"other PID remains boot mode");
 must(!frf_native_usb_mouse_3825_report_ready_for(0,0u,0x3825u,
      optical_3825,sizeof optical_3825-1u),"short descriptor must stay boot");
 must(!frf_native_usb_mouse_3825_report_ready_for(0,0u,0x3825u,
      changed,sizeof changed),"same VID/PID different layout stays boot");
 must(frf_native_usb_mouse_3825_report_ready_for(0,0u,0x3825u,
      optical_3825,sizeof optical_3825),"observed exact descriptor matches");
 uint8_t n[4]={0};
 const uint8_t wheel_up[]={1u,3u,0x19u,0x30u,0xffu,1u};
 must(frf_native_usb_mouse_decode_for(0,wheel_up,sizeof wheel_up,n),
      "decode report-ID=1 packed 12-bit X/Y and wheel");
 must(n[0]==3u && (int8_t)n[1]==25 && (int8_t)n[2]==-13 &&
      (int8_t)n[3]==1,"normal x+25 y-13 wheel+1");
 frf_native_usb_mouse_report(n,sizeof n);
 must(moves==1u && dx==25 && dy==-13 && buttons==3u,
      "mouse buttons/movement stay live");
 must(nkeys==2u && keyq[0]==0x7bu && keyq[1]==0xfbu,
      "R146 wheel sign matches released NewMouse mapping");
 const uint8_t wheel_down[]={1u,2u,0xc0u,0x1fu,0x02u,0xffu};
 must(frf_native_usb_mouse_decode_for(0,wheel_down,sizeof wheel_down,n),
      "negative x and wheel decode");
 must(n[0]==2u && (int8_t)n[1]==-64 && (int8_t)n[2]==33 &&
      (int8_t)n[3]==-1,"normal x-64 y+33 wheel-1");
 frf_native_usb_mouse_report(n,sizeof n);
 must(moves==2u && dx==-64 && dy==33 && buttons==2u,
      "button/movement still work with negative wheel");
 must(nkeys==4u && keyq[2]==0x7au && keyq[3]==0xfau,
      "R146 negative wheel emits original up key pair");
 /* Wrong report ID, short report, wrong signed axes must be ignored.
    This specifically catches treating the ID byte as boot buttons. */
 const uint8_t other_id[]={2u,3u,0x19u,0x30u,0xffu,1u};
 must(!frf_native_usb_mouse_decode_for(0,other_id,sizeof other_id,n),
      "other report ID not mouse");
 must(!frf_native_usb_mouse_decode_for(0,wheel_up,5u,n),
      "five-byte truncated wire report not mouse");
 /* A plain HP-style boot report works without invoking report-mode. */
 const uint8_t hp[]={1u,7u,0xfcu,0xffu};
 frf_native_usb_mouse_report(hp,4u);
 must(moves==3u && dx==7 && dy==-4 && buttons==1u && nkeys==6u,
      "four-byte boot mouse remains supported");
 printf("PASS M3825: exact 0000:3825 Report-ID=1 6B layout, packed 12-bit signed X/Y, wheel, buttons, boot-HP guarded\n");
 return 0;
}
