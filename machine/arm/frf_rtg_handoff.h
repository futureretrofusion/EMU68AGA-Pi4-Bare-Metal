/* EMU68AGA bare-metal: RTG/AGA HDMI HVS ownership policy.
 * SPDX-License-Identifier: GPL-2.0-only
 * Pure state machine; no HVS writes or application-specific behavior.
 */
#ifndef FRF_RTG_HANDOFF_H
#define FRF_RTG_HANDOFF_H
#include <stdint.h>

typedef struct {
    uint32_t boot_list;
    uint32_t external_list;
    unsigned frames;
    unsigned rtg_owns;
    unsigned saw_native_off;
    unsigned prev_native;
    unsigned takeovers;
    unsigned returns;
} frf_rtg_handoff;

static inline void frf_rtg_handoff_init(frf_rtg_handoff *h, uint32_t boot)
{
    *h = (frf_rtg_handoff){0};
    h->boot_list = boot;
}

/* Call once per completed AGA frame.
 * external_valid is a checked VC4/VC6 HVS display-list distinct from ours.
 * A new external GPU display list is evidence P96 or another output owner
 * has taken HDMI. Do not steal it back merely because AGA is still rendering.
 *
 * Reclaim native output only after a native-blank -> native-active edge,
 * which is the normal handover on a WHDLoad/native screen transition.
 */
static inline int frf_rtg_handoff_step(frf_rtg_handoff *h,
                                        uint32_t live,
                                        uint32_t own_a, uint32_t own_b,
                                        int native, int external_valid,
                                        int had_aga_output)
{
    int external = external_valid &&
                   live != 0 && live != own_a && live != own_b &&
                   live != h->boot_list;
    int rising = native && !h->prev_native;
    (void)had_aga_output; /* validated external list is ownership evidence immediately */
    if (external) {
        if (!h->rtg_owns) {
            ++h->takeovers;
            h->rtg_owns = 1;
            h->saw_native_off = 0;
        }
        h->external_list = live;
    }
    if (h->rtg_owns) {
        if (!native) h->saw_native_off = 1;
        if (rising && h->saw_native_off) {
            h->rtg_owns = 0;
            h->saw_native_off = 0;
            ++h->returns;
        }
    }
    h->prev_native = !!native;
    if (h->frames < 0xffffu) ++h->frames;
    return h->rtg_owns;
}
/* Blank pixels are not an ownership request. Keep presenting the actual
 * rendered frame while our native list owns HDMI. Explicit RTG yield wins. */
static inline int frf_native_present(int native, int own_list, int rtg_owns, int explicit_yield)
{
    return !rtg_owns && !explicit_yield && (native || own_list);
}
/* Standalone WHDLoad may restore the desktop without re-writing its HVS
 * list. Track desktop context independently of blank frame count. */
typedef struct {
    uint32_t os_vbr, os_copper;
    unsigned known, vbr_away, copper_away, restored, release_latch;
    uint32_t candidate_vbr, candidate_copper;
    unsigned desktop_stable;
} frf_desktop_return;
static inline int frf_desktop_return_step(frf_desktop_return *d,
        int desktop, int own, int native, uint32_t vbr, uint32_t copper, int explicit_leave)
{
    if (explicit_leave) {
        d->release_latch = 1; d->restored = 0;
        d->vbr_away = d->copper_away = 0;
        return 1;
    }
    /* Wait for a genuinely inactive native display after release, then
       permit the next native screen to claim HDMI. */
    if (d->release_latch) {
        if (!native) d->release_latch = 0;
        return 1;
    }
    if (desktop && !own && !native) {
        if (!d->known) {
            d->os_vbr = vbr; d->os_copper = copper; d->known = 1;
        } else if (vbr == d->os_vbr && copper && !d->os_copper) {
            d->os_copper = copper;
        }
        /* Refresh baseline only after a stable external desktop, not a
           brief pre-game VBR change before its first rendered frame. */
        if (vbr != d->candidate_vbr || copper != d->candidate_copper) {
            d->candidate_vbr = vbr; d->candidate_copper = copper;
            d->desktop_stable = 0;
        } else if (d->desktop_stable < 100u && ++d->desktop_stable == 100u) {
            d->os_vbr = vbr; d->os_copper = copper;
        }
        d->vbr_away = d->copper_away = d->restored = 0;
        return 0;
    }
    d->desktop_stable = 0;
    if (!own || !d->known) return 0;
    if (vbr != d->os_vbr) d->vbr_away = 1;
    if (d->os_copper && copper && copper != d->os_copper) d->copper_away = 1;
    /* A moved VBR returning to its desktop value is evidence of an exit;
       NoVBRMove can instead restore a known nonzero OS Copper list.
       Require blanking and two consecutive matching observations. */
    int vbr_restored = d->vbr_away && vbr == d->os_vbr;
    int cop_restored = d->copper_away && d->os_copper && copper == d->os_copper && vbr == d->os_vbr;
    if (!native && (vbr_restored || cop_restored)) {
        if (++d->restored >= 2) {
            d->vbr_away = d->copper_away = d->restored = 0;
            return 1;
        }
    } else d->restored = 0;
    return 0;
}
/* A desktop-to-AGA transition needs a real picture, not merely DMA on.
 * Only gate a new claim over an external desktop; never gate ongoing games.
 * Three consecutive useful frames filter one-frame register/Copper changes.
 * A changed Copper with unchanged VBR supports NoVBRMove and native screens.
 * With no baseline, real picture data alone is the fallback.
 */
typedef struct {
    unsigned useful_run;
} frf_native_claim;
static inline int frf_native_claim_step(frf_native_claim *c,
        const frf_desktop_return *d, int desktop, int own, int native,
        int display_lines, int had_data, uint32_t vbr, uint32_t copper)
{
    if (own || !desktop) { c->useful_run = 0; return native; }
    int os_context = d->known && d->os_copper &&
                     vbr == d->os_vbr && copper == d->os_copper;
    if (!native || display_lines < 16 || !had_data || !copper || os_context) {
        c->useful_run = 0;
        return 0;
    }
    if (c->useful_run < 3u) ++c->useful_run;
    return c->useful_run >= 3u;
}
#endif
