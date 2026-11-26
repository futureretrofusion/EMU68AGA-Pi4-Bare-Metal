/* Read-only runtime development capture. Not the WHDLoad slot interface. */
#ifndef FRF_SNAP_DISPATCH_H
#define FRF_SNAP_DISPATCH_H
#include <stddef.h>
#include <stdint.h>
#include "frf_snap_vcia.h"
#ifdef FRF_SNAP_DEV_CAPTURE
void frf_snap_request_capture(void);
unsigned frf_snap_take_request(void);
void frf_snap_protocol_word(unsigned word);
int frf_snap_request_slot(unsigned slot);
unsigned frf_snap_slot_count(void);
unsigned frf_snap_slot_used(unsigned slot);
int frf_snap_slot_status(void);
void frf_snap_capture_dispatch(const void *ctx,size_t ctx_bytes,uint32_t pc,unsigned op);
int frf_vcia_snapshot_capture(struct frf_vcia_snapshot *dst);
void frf_vcia_snapshot_rebase(uint64_t pause_ticks);
#endif
#endif
