/* SPDX-License-Identifier: GPL-2.0-only
 * Only compatibility entry points for the retired donor-Amiga RGB bus.
 * In a virtual build the old rgb_run was never enabled. Native AGA/HAM
 * rendering, HVS, HDMI and all frame buffers remain in the core/aga_hvs.
 */
#include <stdint.h>
#include "aga_glue.h"
#ifndef FRF_VIRTUAL_AGA
#error "Virtual RGB compatibility only"
#endif
void aga_rgbout_set_block(uint32_t a){(void)a;}
void aga_rgbout_set_os_list(uint32_t a){(void)a;}
void aga_rgbout_set_hdmi_off(int a){(void)a;}
void aga_rgbout_set_offset(int a,int b){(void)a;(void)b;}
void aga_rgbout_set_size(int a){(void)a;}
void aga_rgbout_set_fps25(int a){(void)a;}
void aga_rgbout_set_doublebuf(int a){(void)a;}
void aga_rgbout_set_auto(int a){(void)a;}
void aga_rgbout_set_c32(int a){(void)a;}
void aga_rgbout_set_dither(int a){(void)a;}
void aga_rgbout_set_tone(const uint8_t *a,int b,int c){(void)a;(void)b;(void)c;}
void aga_rgbout_calibrate(int a){(void)a;}
int aga_rgbout_hdmi_off(void){return 0;}
void aga_rgbout_start(uint32_t a){(void)a;aga_diag_set(AGA_D_RGB_STATE,0);}
void aga_rgbout_stop(void){}
void aga_rgbout_frame(const uint32_t *a,int b,int c){(void)a;(void)b;(void)c;}
void aga_rgbout_line(int a,int b,const uint32_t *c){(void)a;(void)b;(void)c;}
void aga_rgbout_bus_service(void){}
