/* SPDX-License-Identifier: GPL-2.0-only */
#include "frf_bt_hid.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define F(id,k,i,b,w,s,l,h) {id,k,i,w,s,b,l,h}
int main(void){
 struct frf_bt_input s,old;
 frf_bt_hid_reset(&s);assert(s.hat==-1);
 const struct frf_bt_field mouse[]={F(1,FRF_BT_BUTTON,0,0,1,0,0,1),F(1,FRF_BT_BUTTON,1,1,1,0,0,1),F(1,FRF_BT_X,0,8,8,1,-127,127),F(1,FRF_BT_Y,0,16,8,1,-127,127),F(1,FRF_BT_WHEEL,0,24,8,1,-127,127),F(2,FRF_BT_BUTTON,2,0,1,0,0,1)};
 unsigned cases=0;
 for(unsigned x=0;x<256;x++)for(unsigned y=0;y<256;y++){
  uint8_t p[]={3,x,y,255};
  assert(frf_bt_hid_decode(FRF_BT_MOUSE,mouse,6,1,p,4,&s));
  assert(s.dx==(x>=128?(int)x-256:(int)x));assert(s.dy==(y>=128?(int)y-256:(int)y));assert(s.wheel==-1&&s.buttons==3);cases++;
 }
 uint8_t extra[]={1};assert(frf_bt_hid_decode(FRF_BT_MOUSE,mouse,6,2,extra,1,&s));assert(s.buttons==7&&s.dx==0&&s.wheel==0);
 uint8_t p[]={0,0,0,1};assert(frf_bt_hid_decode(FRF_BT_MOUSE,mouse,6,1,p,4,&s));assert(s.buttons==4&&s.wheel==1);
 old=s;assert(!frf_bt_hid_decode(FRF_BT_MOUSE,mouse,6,1,p,3,&s));assert(!memcmp(&s,&old,sizeof s));
 assert(!frf_bt_hid_decode(FRF_BT_MOUSE,mouse,6,99,p,4,&s));assert(!memcmp(&s,&old,sizeof s));
 const struct frf_bt_field pad[]={F(0,FRF_BT_X,0,0,8,0,0,255),F(0,FRF_BT_Y,0,8,8,0,0,255),F(0,FRF_BT_HAT,0,16,4,0,0,7),F(0,FRF_BT_BUTTON,31,20,1,0,0,1)};
 frf_bt_hid_reset(&s);
 for(unsigned a=0;a<256;a++)for(unsigned h=0;h<16;h++){
  uint8_t d[]={a,255-a,h|16};
  assert(frf_bt_hid_decode(FRF_BT_PAD,pad,4,0,d,3,&s));assert(s.axis[0]==(int)a*254/255-127);
  assert(s.axis[1]==(255-(int)a)*254/255-127);assert(s.hat==(h<8?(int)h:-1));assert(s.buttons==0x80000000u);cases++;
 }
 const struct frf_bt_field wide[]={F(0,FRF_BT_X,0,3,32,1,INT32_MIN,INT32_MAX)};
 uint8_t w[]={0,0,0,0,4};assert(frf_bt_hid_decode(FRF_BT_MOUSE,wide,1,0,w,5,&s));assert(s.dx==INT32_MIN);
 old=s;assert(!frf_bt_hid_decode(FRF_BT_MOUSE,wide,1,0,w,4,&s));assert(!memcmp(&s,&old,sizeof s));
 frf_bt_hid_reset(&s);assert(!s.buttons&&!s.dx&&!s.dy&&!s.wheel&&s.hat==-1);
 printf("PASS R159B: %u HID report cases; wheel, split IDs, signed fields, hats, 32nd button, truncated report atomic rejection, disconnect reset\n",cases);
}
