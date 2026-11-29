/* Standalone virtual CIA snapshot layout. Never imports host pointers.
 * SPDX-License-Identifier: GPL-2.0-only
 */
#ifndef FRF_SNAP_VCIA_H
#define FRF_SNAP_VCIA_H
#include <stdint.h>
struct frf_vcia {
    uint8_t pra, prb, ddra, ddrb;
    uint16_t ta, tb, la, lb;
    uint32_t tod, alarm, tod_latch;
    uint8_t sdr, icr, imask, cra, crb;
    uint8_t tod_latched, tod_running;
};
struct frf_vcia_snapshot {
    struct frf_vcia cia[2];
    uint64_t e_frac, a_tod_frac, b_tod_frac, freq;
    uint32_t overlay;
    uint8_t takeover_pending;
    uint8_t tx_active,tx_sdr,wait_ack,ack_active,qcount;
    uint8_t queue[63];
    uint64_t tx_remaining,ack_elapsed,next_remaining;
};
static inline int frf_vcia_snapshot_valid(const struct frf_vcia_snapshot *s,uint64_t freq){
    if(!s||!freq||s->freq!=freq||s->overlay||s->takeover_pending||
       s->e_frac>=freq||s->a_tod_frac>=freq||s->b_tod_frac>=freq)return 0;
    if(s->tx_active>1||s->wait_ack>1||s->ack_active>1||s->qcount>63||
       (s->tx_active&&s->wait_ack)||(s->ack_active&&!s->wait_ack)||
       s->tx_remaining>freq||s->ack_elapsed>freq||s->next_remaining>freq||
       (!s->tx_active&&s->tx_remaining)||(!s->ack_active&&s->ack_elapsed))return 0;
    for(unsigned i=0;i<2;i++){
        const struct frf_vcia *c=&s->cia[i];
        if(c->tod>0xffffffu||c->alarm>0xffffffu||c->tod_latch>0xffffffu||
           (c->imask&~0x1fu)||c->tod_latched>1||c->tod_running>1)return 0;
    }
    return 1;
}
#endif
