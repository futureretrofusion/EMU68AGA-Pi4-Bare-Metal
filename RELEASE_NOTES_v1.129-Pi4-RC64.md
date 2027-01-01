# EMU68AGA Bare Metal 1.129-Pi4 RC64 (experimental)

**Experimental pre-release, not a stable release.** Keep a backup of your SD card, and your old kernel to go back to.

## Fixed since RC53

- **PowerPC with Kickstart 3.1** no longer crashes at start-up (alert 8000 0006). The PowerPC library called an exec function,
  `NewMinList()`, that Kickstart 3.1 does not have.
- **`ppc=on` in `cmdline.txt` works.** It was read as off.
- **A FAT32 partition on the same USB drive as Amiga partitions** is mounted again. This needs the CaffeineOS ROM, with Neptune off.
- **With Neptune on, F12 opens the menu** and F11 does not.
- **VideoCore.card 2.x**: its screen interrupt is switched off while its AmigaOS is not running.
- **Save settings** no longer needs the `emmc` overlay in `config.txt`.
- **Neptune**: keyboard, mouse and pads go on working in games. Our USB takes over when a game stops AmigaOS.
- **USB 3 hubs** no longer hang the USB. Devices in the blue sockets run at USB 2 speed.
- **Every FAT32 USB drive can be written to**, not only the first one.
- **Pi clock and temperature** are shown on models with more than 1 GB too, the Pi 400 among them.

## New

- **Early Startup**: press Ctrl + Shift + F12 just after a reset, or choose F12 > Start-up > **Early Startup menu**. Before, the
  keys counted only in the moment before AmigaOS started.
- **Save for this game** keeps the picture settings for each WHDLoad game, without agaboot.
- **Wired Xbox 360 pads**.

## Not yet confirmed on real hardware

RC63, the test version before this one, starts and runs on a real Pi 4 with 1 GB. Still to be confirmed:

- PowerPC with Kickstart 3.1: tested in our Pi 3 emulator only, where AmigaOS gets past the crash. WarpOS programs on 3.1 are untested.
- Early Startup by key after a reset: tested in our Pi 4 emulator only. The new menu entry has not been tried.
- The FAT32 partition beside Amiga partitions: tested in our emulators only.
- Neptune on: keyboard, mouse and pads in games.
- Clock and temperature on a Pi 4 or Pi 400 with more than 1 GB. On a 1 GB Pi 4 they show.
- USB 3 hubs, the blue sockets, writing to a second FAT32 drive, and wired Xbox 360 pads.

Please report what works and what does not.

## Installing

See [Installing](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/blob/main/docs/INSTALL_RC64.md). Settings saved in the old kernel are not taken over: set them again
in the menu and choose Save settings.

We recommend the 2 MB CaffeineOS ROM with the CaffeineOS system it belongs to. No Kickstart ROM, AmigaOS files or games are included.

## Contributors and testers

- **Balfourd**: USB testing on the Pi 3 and Pi 4
- **D Vogel**: AGS bare metal testing
- **Gennaro gtv3000**: kernel and USB joypad testing
- **RetroPsyche**: PiStorm and TheA1200 testing

Thank you all for your help with EMU68AGA.

Emu68 26.0 is by Michal Schulz and contributors (MPL-2.0), AGA-Storm 1.129 by Astair86 (GPL-2.0). The source of this version is
under its tag.
