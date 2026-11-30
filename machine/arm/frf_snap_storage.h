/* Snapshot storage guard, shared with host regression test.
 * SPDX-License-Identifier: GPL-2.0-only
 */
#ifndef FRF_SNAP_STORAGE_H
#define FRF_SNAP_STORAGE_H
#include "aga/chipset.h"
enum { FRF_SNAP_USB_BUSY=8, FRF_SNAP_FLOPPY_MEDIA=11, FRF_SNAP_FLOPPY_DMA=12 };
#ifdef FRF_PI4_XHCI_HID
#include "frf_usb_mass.h"
static inline int frf_snap_usb_busy(const volatile struct frf_um_shared *m)
{
    if (!m || m->magic != FRF_UM_MAGIC) return 0;
    unsigned st=__atomic_load_n(&m->state,__ATOMIC_ACQUIRE);
    return st==FRF_UM_REQ || st==FRF_UM_BUSY;
}
#endif
static inline unsigned frf_snap_floppy_reason(const aga_t *a)
{
    int st=aga_disk_snapshot_status(a);
    return st==AGA_SNAP_DISK_DMA ? FRF_SNAP_FLOPPY_DMA :
           st==AGA_SNAP_DISK_MEDIA ? FRF_SNAP_FLOPPY_MEDIA : 0;
}
#endif
