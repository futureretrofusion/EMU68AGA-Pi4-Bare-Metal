/* SPDX-License-Identifier: GPL-2.0-only
 * FRF standalone Bluetooth HID report adapter, informed by AGA-STORM 1.124.
 * Transport independent: does not own UART, pairing, USB or guest memory. */
#ifndef FRF_BT_HID_H
#define FRF_BT_HID_H
#include <stdint.h>
enum frf_bt_field_kind { FRF_BT_BUTTON=1,FRF_BT_X,FRF_BT_Y,FRF_BT_WHEEL,FRF_BT_Z,FRF_BT_RX,FRF_BT_RY,FRF_BT_RZ,FRF_BT_HAT };
enum frf_bt_kind { FRF_BT_MOUSE=1,FRF_BT_PAD=2 };
struct frf_bt_field { uint8_t id,kind,index,bits,is_signed; uint16_t bit; int32_t min,max; };
struct frf_bt_input { uint32_t buttons; int16_t axis[6]; int8_t hat; int32_t dx,dy,wheel; };
/* Caller supplies validated HID fields. All matching fields are checked
 * before changing state; distinct report IDs retain other button/axis state. */
int frf_bt_hid_decode(unsigned kind,const struct frf_bt_field *fields,unsigned count,
                     uint8_t id,const uint8_t *report,unsigned length,struct frf_bt_input *state);
void frf_bt_hid_reset(struct frf_bt_input *state);
#endif
