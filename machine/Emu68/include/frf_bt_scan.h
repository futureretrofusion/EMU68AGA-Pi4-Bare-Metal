/* SPDX-License-Identifier: GPL-2.0-only
 * Standalone Bluetooth LE discovery; no connections or automatic pairing.
 * Single CPU owner; publish catalogue snapshots only via a future UI bridge. */
#ifndef FRF_BT_SCAN_H
#define FRF_BT_SCAN_H
#include "frf_bt_hci.h"
#define FRF_BT_SCAN_MAX 32u
struct frf_bt_device {
 uint8_t address[6],address_type,connectable,name_quality,hid;
 int8_t rssi;
 uint16_t appearance;
 uint32_t reports;
 char name[32];
};
struct frf_bt_catalogue {
 struct frf_bt_device device[FRF_BT_SCAN_MAX];
 unsigned count;uint32_t malformed,dropped;
};
enum { FRF_BT_SCAN_IDLE,FRF_BT_SCAN_EVENT_MASK,FRF_BT_SCAN_LE_MASK,FRF_BT_SCAN_PARAMS,FRF_BT_SCAN_ENABLE,FRF_BT_SCAN_ACTIVE,
 FRF_BT_SCAN_DISABLE,FRF_BT_SCAN_DONE,FRF_BT_SCAN_ERROR };
struct frf_bt_scan {
 struct frf_bt_hci hci;
 struct frf_bt_catalogue catalogue;
 uint64_t duration,command_timeout,active_start;
 uint8_t state,cancel,needs_reset;
};
/* H4 event body includes event code and parameter length; returns
 * accepted report count, zero for unrelated events, -1 for malformed. */
int frf_bt_scan_event(struct frf_bt_catalogue *,const uint8_t *,unsigned);
int frf_bt_scan_start(struct frf_bt_scan *,uint64_t,uint64_t,uint64_t);
void frf_bt_scan_cancel(struct frf_bt_scan *);
void frf_bt_scan_poll(struct frf_bt_scan *,const struct frf_bt_io *,uint64_t,unsigned);
#endif
