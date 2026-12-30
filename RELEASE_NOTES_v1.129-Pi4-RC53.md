# EMU68AGA Bare Metal 1.129-Pi4 RC53

Release candidate for the Raspberry Pi 4, 30 December 2026, by Future Retro Fusion.

**Experimental: it needs testing.** Keep a backup of your SD card and your old kernel to go back to.

| Part | Version |
|---|---|
| EMU68AGA Bare Metal (our software) | 1.129-Pi4 RC53 |
| Emu68, the processor | 26.0 (commit 3428f78), Michal Schulz |
| AGA-Storm, the chipset | 1.129, selected parts, Astair86 |
| PowerPC | from Emu68 26.0, with powerpc.library 17.15 |

The same numbers are in the menu: F12, then About. It has the same parts as 1.129-Pi3 RC52.

## New since R161

- **Emu68 26.0** as the processor and **AGA-Storm 1.129** parts in the chipset
- **PowerPC** for WarpOS programs, next to the 68040. On at power-on; switch in F12 > Start-up
- **F12 menu** (or Ctrl + F9), over games and RTG screens, with mouse, keyboard or gamepad: Kickstart, start-up drive,
  PAL/NTSC, chipset, chip RAM, picture, sound, disks and controllers
- **Save settings** keeps them over power-off, wherever the kernel file is on the card
- **Bluetooth** for Xbox-type gamepads (Bluetooth LE)
- **USB drives**: floppy images, .hdf drives, partitions of type 0x76, and starting AmigaOS from a folder on a FAT32 drive
- F12 also shows the menu over a native game picture (RC52, a test version, did not)
- Save states for WHDLoad games, pause, safe switching off, RGB lock
- A list of the alerts AmigaOS has shown, with the program that caused them
- `FreeVec32()` in powerpc.library leaves an address of 0 alone (alert 0100 000F when showing pictures)
- From AGA-Storm 1.129: the chipset takes less of the Pi's time (about 14 % less per frame on game-like screens in our PC
  test), and BFEXTS and NBCD give the right result in two special cases

## How the four cores are used

| Core | PowerPC off | PowerPC on |
|---|---|---|
| 0 | 68040: Emu68 translates Amiga code into ARM code and keeps the result | the same |
| 1 | USB and Bluetooth | USB and Bluetooth, and the HDMI sound's upkeep |
| 2 | the HDMI sound's upkeep | the PowerPC |
| 3 | the AGA chipset: picture, blitter, copper, sound | the same |

Only WarpOS programs use the PowerPC. Ordinary Amiga programs and games do not get faster, and save states are not
available while it is on. `ppc=off` in `cmdline.txt` makes it start switched off.

## Saving the settings

- They are stored in the kernel's own file on the SD card. A new kernel starts with the standard settings.
- The FAT partition must be writable for AmigaOS's driver: `dtoverlay=emmc,unit0=rw` in the `[pi4]` part of `config.txt`.
- AmigaOS writes them, so in a WHDLoad game they are saved when the game ends.
- `frf.settings=off` in `cmdline.txt` starts without them.
- After saving, the kernel file no longer matches its published checksum, and it may hold your gamepads' pairing keys.
  Pass on the original file, not that one.

## Tested, and not

**On a real Pi 4:** RC52, the test version before this one, starts and runs. RC53 adds only the fix for the F12 menu in games. The single
features have not been reported on one by one yet.
**In an emulator:** AmigaOS starts from the SD card with the PowerPC on, without an alert. The menu shows and closes
over a native Amiga picture.

Please test F12 in WHDLoad games and the points below, and [report](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/issues) with your USB devices named:

- WarpOS programs, and sound and USB while the PowerPC is busy
- Bluetooth gamepads
- .hdf drives, 0x76 partitions and starting from a USB folder
- Save settings, then a power-off

**Not in this kernel:** Greaseweazle (real floppies), and our USB taking over from Neptune when a game starts. Neptune is the
Amiga-side USB in the CaffeineOS ROM. It is off by default; leave it off for games. USB MIDI has not been checked on the Pi 4.

## Installing

See [docs/INSTALL_RC53.md](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/blob/main/docs/INSTALL_RC53.md).
Kickstart and AmigaOS are not included.

Source, licences and credits: see THIRD_PARTY_NOTICES.md and `machine/MERGE_PROVENANCE*.txt` in the source of this version.
Please support Emu68 and AGA-Storm too.
