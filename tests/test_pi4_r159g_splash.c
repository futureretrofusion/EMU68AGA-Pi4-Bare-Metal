/* SPDX-License-Identifier: MPL-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "frf_pi4_splash.h"
extern const uint16_t frf_pi4_splash_pixels[1280*720];
static void test(unsigned w,unsigned h){
 unsigned pitch=w*2+16;
 uint8_t *buf=malloc((size_t)pitch*h+32);assert(buf);
 memset(buf,0xa5,(size_t)pitch*h+32);
 assert(frf_pi4_draw_splash(buf+16,pitch,w,h));
 unsigned dw=w,dh=h;
 if(w*720>h*1280)dw=h*1280/720;else dh=w*720/1280;
 unsigned x0=(w-dw)/2,y0=(h-dh)/2;
 for(unsigned y=0;y<h;y++){
  const uint16_t *row=(const uint16_t*)(buf+16+(size_t)y*pitch);
  for(unsigned x=0;x<w;x++){
   uint16_t expected=0;
   if(x>=x0&&x<x0+dw&&y>=y0&&y<y0+dh){
    unsigned sx=(x-x0)*((1280u<<16)/dw)>>16;
    unsigned sy=(y-y0)*((720u<<16)/dh)>>16;
    expected=frf_pi4_splash_pixels[sy*1280+sx];
   }
   assert(row[x]==expected);
  }
  for(unsigned i=w*2;i<pitch;i++)assert(buf[16+(size_t)y*pitch+i]==0xa5);
 }
 for(unsigned i=0;i<16;i++){assert(buf[i]==0xa5);assert(buf[16+(size_t)pitch*h+i]==0xa5);}
 free(buf);
}
int main(void){
 test(1280,720);test(1920,1080);test(640,480);test(800,600);test(1024,768);test(720,1280);test(320,240);
 uint16_t small[4]={0};
 assert(!frf_pi4_draw_splash(small,2,2,2));
 assert(!frf_pi4_draw_splash(0,4,2,2));
 assert(!frf_pi4_draw_splash(small,4,0,2));
 puts("PASS R159G: seven framebuffer sizes, aspect fit, byte-preserving RGB565, pitch padding and guard bytes");
}
