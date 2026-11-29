/* SPDX-License-Identifier: MIT
 * Standalone ABI firewall. No MMIO, GPIO, locks, CPLD, or bus backend.
 * The legacy compatibility symbols are deliberately inert. An unexpected
 * invocation of a transfer increments a RAM-only counter for diagnostics.
 * Do not use these symbols to implement virtual peripherals. */
#include "ps_protocol.h"
#ifndef FRF_VIRTUAL_AGA
#error "Standalone backend only"
#endif
volatile uint32_t frf_legacy_bus_attempts;
#if defined(AGA_PROBES)
volatile uint64_t ps_bus_wait_ticks[4],ps_bus_hold_ticks[4],ps_bus_wait_max[4];
volatile uint32_t ps_bus_count[4];
#endif
volatile int housekeeper_enabled,ignore_reset;
volatile unsigned char bus_lock;
static inline void denied(void){__atomic_fetch_add(&frf_legacy_bus_attempts,1,__ATOMIC_RELAXED);}
#define R32(n,v) unsigned int n(unsigned int a){(void)a;denied();return v;}
#define W32(n) void n(unsigned int a,unsigned int v){(void)a;(void)v;denied();}
R32(ps_read_8,0xffu) R32(ps_read_16,0xffffu) R32(ps_read_32,0xffffffffu)
R32(ps_read_8_int,0xffu) R32(ps_read_16_int,0xffffu) R32(ps_read_32_int,0xffffffffu)
R32(ps_read_8_nolock,0xffu) R32(ps_read_16_nolock,0xffffu) R32(ps_read_32_nolock,0xffffffffu)
W32(ps_write_8) W32(ps_write_16) W32(ps_write_32)
W32(ps_write_8_int) W32(ps_write_16_int) W32(ps_write_32_int)
W32(ps_write_8_nolock) W32(ps_write_16_nolock) W32(ps_write_32_nolock)
uint64_t ps_read_64(unsigned a){(void)a;denied();return UINT64_MAX;}
uint128_t ps_read_128(unsigned a){(void)a;denied();return (uint128_t){.hi=UINT64_MAX,.lo=UINT64_MAX};}
void ps_write_64(unsigned a,uint64_t v){(void)a;(void)v;denied();}
void ps_write_128(unsigned a,uint128_t v){(void)a;(void)v;denied();}
void ps_bus_acquire(void){denied();}
void ps_bus_release(void){}
void ps_send_reset(void){denied();}
void ps_pulse_reset(void){denied();}
void ps_setup_protocol(void){denied();}
void ps_reset_state_machine(void){denied();}
void ps_memtest(unsigned n){(void)n;denied();}
void ps_buptest(unsigned n,unsigned m){(void)n;(void)m;denied();}
void ps_housekeeper(void){denied();}
unsigned ps_get_ipl_zero(void){return 1;}
void wb_init(void){}
void wb_task(void){}
void wb_waitfree(void){}
void wb_push(uint32_t a,uint32_t v,uint8_t s){(void)a;(void)v;(void)s;denied();}
void fastSerial_init(void){}
void fastSerial_putByte(uint8_t v){(void)v;}
void bitbang_putByte(uint8_t v){(void)v;}
void force_pistorm_model(uint8_t model){(void)model;}
int ps_cpld_load(const uint8_t *d,int n,int p,int v){(void)d;(void)n;(void)p;(void)v;denied();return -1;}
