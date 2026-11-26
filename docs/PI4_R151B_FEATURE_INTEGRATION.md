# Pi4 R151B — native feature integration candidate

Based on R151A commit 2edee7a, not R146. AGA-STORM 1.123 is the newest
locally available upstream archive; this remains a selective/partial
port, not full upstream parity. Keep the existing Pi4 xHCI host, RDB
read/write configuration, triple-buffer HVS and RTG handoff.

Included:
- R146 wheel bridge and tested direction correction; exact 0000:3825
  report-protocol opt-in; other mice retain existing protocol policy.
- R147 IRQ6/RESET IPL, R148 atomic beam, R149A Sharp softness,
  R149B/C and R150A/B native/RTG switching, R150 native OSD.
- New live HDMI volume controls (mute, 100/150/200/300/400%) and
  cumulative decoded wheel count in the native OSD heading.
- Four state slots in scrollable OSD. SAVE STATE and LOAD STATE
  explicitly show NOT READY and do not perform any memory or disk IO.
- R151A chipset state serializer/validation and PackBits codec.
- New independently tested WHDLoad memory manifest validator
  rejects overlap, missing baseline, free blocks, reserved regions,
  mapping failures, missing slave/ExpMem, oversized/overflowed ranges.
  This header is not connected to live capture/restore.

Remaining: guest WHDLoad startup/cleanup integration, safe mapping and
allocation discovery, CPU/JIT and virtual CIA capture, bounded core3
hold, guest RAM restore and atomic .ss files inside each game's
WHDLoad drawer. No on-disk save states or live load/restore in R151B.
Full 1.123 sprite/playfield/timing and other upstream changes remain
to be audited individually; no blanket replacement of the Pi4 core.

Test build only; no physical Pi4 verification. Preserve the working
SD kernel. The old RC13/14 Pi3 USB code is not imported.
