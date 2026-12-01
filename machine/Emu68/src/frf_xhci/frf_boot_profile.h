#ifndef FRF_BOOT_PROFILE_H
#define FRF_BOOT_PROFILE_H
#include <stdint.h>
enum frf_usb_mark_id {
    U_START, U_CAL, U_PCIE, U_FW, U_CAPS, U_CTRL, U_ROOT_RESET,
    U_ROOT_ADDR, U_ROOT_CFG, U_HUB_POWER, U_HUB_STATUS, U_HUB_DONE,
    U_SCAN, U_HID, U_MSC, U_READY, U_COUNT
};
enum frf_usb_total_id {
    U_INLINE_MSC, U_EXT_HUB, U_PORT1, U_PORT2, U_PORT3, U_PORT4, U_TOTAL_COUNT
};
#if defined(FRF_BOOT_POST) && defined(FRF_VIRTUAL_AGA) && defined(FRF_PI4_XHCI_HID)
extern uint64_t frf_usb_prof_ticks[U_COUNT],frf_usb_prof_totals[U_TOTAL_COUNT];
static inline uint64_t frf_usb_prof_now(void)
{
    uint64_t t;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r"(t));
    return t;
}
static inline void frf_usb_prof_mark(unsigned i)
{
    __atomic_store_n(&frf_usb_prof_ticks[i],frf_usb_prof_now(),__ATOMIC_RELEASE);
}
static inline void frf_usb_prof_add(unsigned i,uint64_t t)
{
    if(i<U_TOTAL_COUNT && t)
        __atomic_fetch_add(&frf_usb_prof_totals[i],frf_usb_prof_now()-t,__ATOMIC_RELAXED);
}
struct frf_usb_prof_scope { unsigned index; uint64_t start; };
static inline void frf_usb_prof_close(struct frf_usb_prof_scope *p)
{ frf_usb_prof_add(p->index,p->start); }
#define FRF_USB_PROF_SCOPE(i) struct frf_usb_prof_scope prof_scope __attribute__((cleanup(frf_usb_prof_close)))={(i),frf_usb_prof_now()}
#else
#define frf_usb_prof_mark(i) ((void)0)
#define frf_usb_prof_now() ((uint64_t)0)
#define frf_usb_prof_add(i,t) ((void)(t))
#define FRF_USB_PROF_SCOPE(i) ((void)0)
#endif
#endif
