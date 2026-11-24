EMU68AGA Pi4 R146-M3825 — USB OPTICAL MOUSE 0000:3825 report-wheel fix
Local hardware-specific TEST CANDIDATE, 24 November 2026.

USER'S MOUSE (identified live on Studio Main):
 USB ID 0000:3825 "USB OPTICAL MOUSE", low-speed HID 1.11.
 Mouse interface subclass Boot, protocol Mouse (2), endpoint IN 0x81,
 wMaxPacketSize=6. HID report descriptor exactly 66 bytes.
 Report ID=1. Buttons=bits 8..10, padding 11..15.
 X=bits 16..27 signed 12-bit; Y=bits 28..39 signed 12-bit.
 Wheel=bits 40..47 signed 8-bit.
 Six report bytes = [ID1, buttons, packed X/Y(3B), wheel].
 Boot protocol exposes pointer/buttons but not this 6-byte wheel report.

HOW FIX WORKS:
 - Preserve R146's functioning boot-mouse behaviour for all other mice,
   particularly 03f0:4d41 HP PixArt mouse.
 - Only for VID 0000/PID 3825 and *identical 66-byte HID descriptor*,
   preflight native C decoder against packed X+25/Y-13/wheel+1 report.
 - Then request SET_PROTOCOL(report) for exactly that USB interface,
   before asynchronous polling starts; decode using report ID 1,
   mouse 12-bit signed X/Y, normal 3 buttons and signed wheel.
 - Pass normalized 4-byte report into existing R146 NewMouse CIA bridge,
   preserving current wheel polarity / raw 0x7A / 0x7B key-pair mapping.
 - If SET_PROTOCOL(report) fails, leave mouse in boot mode.
 - If two live reports are invalid, attempt SET_PROTOCOL(boot)
   for ONLY this mouse and disable ID stripping; do not feed
   malformed reports to Workbench (fail-safe pointer recovery).
 - No Poseidon/AmigaOS USB driver; ARM native xHCI path only.

Tests PASSED:
 - Pi4 AArch64 big-endian release cross-build
 - 0000:3825 real 66-byte HID descriptor and synthetic 6B reports
 - Signed X/Y 12-bit packing, wheel key-pair, 3 mouse buttons
 - Fallback policy: unknown VID/PID and same ID+changed descriptor reject
 - Legacy R146 NewMouse wheel regression
 - R143 joystick analog Y axis regression
 - R142 RDB/MSC LUN/write-routing regression
 - Kernel image size 4,821,024 B, SHA256 in SHA256SUMS.txt

NOT YET VERIFIED:
 - Physical mouse on Pi4 and CaffeineOS scrolling, actual SET_PROTOCOL
   success, and fallback behaviour with real USB transfers.
 - Physical up/down polarity of this particular new mouse.
 - Other clones with different descriptors.

INSTALL ONLY after the correct Pi4 SD card has been verified:
 Copy kernel into the FAT32 boot partition and select in config.txt:
 [pi4]
 kernel=emu68-pi4-r146-m3825-wheel-rdb-rw.img
 Keep HDMI mode 1280x720p50, scanlines, RDB, FAT32 and settings as-is.
 Back up config.txt before changing it.

ROLLBACK:
 kernel=emu68-pi4-r146-wheel-direction-mouse-rdb-rw.img

The Pi4 SD was NOT inserted in the Studio Main reader at build time;
no card or filesystem was changed. Git branch pi4-r146-mouse3825-wheel
forked from stable R146 commit df7fe8a. The independent R147 Paula
IRQ and RESET work is preserved on its own branch, NOT included.

No Kickstart ROMs, Workbench, HDFs, games or other copyrighted assets.
