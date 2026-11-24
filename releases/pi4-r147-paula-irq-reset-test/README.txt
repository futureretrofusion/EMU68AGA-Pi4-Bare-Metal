EMU68AGA Bare Metal Pi4 R147 — Paula IRQ + Reset Compatibility TEST
24 November 2026 — isolated development candidate, NOT deployed
Based on last published R146 mouse wheel + RDB release, Git commit df7fe8a.

These corrections were selectively ported from AGA-STORM 1.122/1.123
(not a wholesale upstream branch or replacement of FRF RGBPORT/HAM6).

FIX 1: virtual Paula INTREQ bit14 (aka INTEN) as IPL6 source:
  - Include pending bit14 in virtual IPL priority selection.
  - Allow writes to INTREQ to latch/ack bit14.
  - Honour INTENA master enable; all normal interrupt levels unchanged.
  - No changes to real-hardware EXTER forwarding.
  Source: machine/core/src/custom.c.

FIX 2: 68k RESET's stale virtual IPL:
  - aga_reset() memsets the core's IPL state without calling its hook.
  - Publish emu68_set_aga_ipl(0) AFTER unlocking the chipset.
  - Avoid repeated fake IRQ3 when Kickstart reboots after VERTB pending.
  Source: machine/arm/aga_glue.c.

REGRESSION TESTS (host + AArch64 big-endian kernel):
  PASS actual-core INTREQ/INTENA bit14 latch/ack, IPL6, VERTB priority,
       master enable, independent EXTER, SET/CLR command semantics.
  PASS actual aga_machine_reset() body compiled with mock hooks, IPL
       publication AFTER unlock; preserves control regs; disabled AGA inert.
  PASS R146 USB mouse wheel sign and button / pointer compatibility.
  PASS R143 analog pad Y correction.
  PASS R142 experimental RDB multi-LUN SCSI recovery/read-write routing.
  PASS Pi4 bare-metal AArch64 crossbuild; 4,821,024-byte kernel.
  NOTE: Linker retained legacy RWX LOAD warning; unrelated fallthrough
        warning in core/src/custom.c is pre-existing.
  HARDWARE BOOT, WHDLoad IRQ compatibility, reboot still NOT TESTED.

INSTALL only after explicit consent and correct Pi4 SD verification:
  - Back up FAT32 config.txt and known-good R146 kernel.
  - Copy this R147 .img into Pi4 FAT32 boot root.
  - Change only [pi4] kernel line:
    kernel=emu68-pi4-r147-paula-irq-reset-mousewheel-rdb-rw.img
  - Preserve HDMI 1280x720p50, integer scaling, scanlines, RDB and
    all other SD partitions.
  - On hardware: boot WB, test Workbench pointer/scroll, both buttons,
    RDB mounts, reboot while VERTB activity, AGA titles (especially
    Paula bit14 INTREQ users) and any WHDLoad games available.

Known-good rollback:
  kernel=emu68-pi4-r146-wheel-direction-mouse-rdb-rw.img

Files: kernel image, modified source snapshots, test source, SHA256SUMS.
No Amiga ROM, Workbench, ADF/HDF or other copyrighted game media.
Local dev branch: pi4-r147-paula-irq-reset-compat
No GitHub release/push and no SD-card writes during R147 development.
