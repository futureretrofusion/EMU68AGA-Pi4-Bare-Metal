<p align="center">
  <img src="assets/EMU68AGA_Pi4_README_Banner.webp" alt="EMU68AGA Baremetal Pi4 splash banner" width="100%">
</p>

# EMU68AGA Bare Metal — Raspberry Pi 4

**Future Retro Fusion | Standalone bare-metal Amiga/AGA system for the Raspberry Pi 4**

It integrates Emu68 and the AGA-Storm (formerly AGA-PiStorm) virtual chipset with our own USB, Bluetooth and menu for the Pi 4.
No Amiga and no PiStorm adapter are needed, and there is no Linux under it.

## Latest version: 1.129-Pi4 RC68 (experimental)

> **This is an experimental test version.** Expect faults, keep a backup of your SD card and keep your old kernel to go back to.
> We need people to test it: please
> [report what works and what does not](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/issues).

**[Download the kernel](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/releases/tag/v1.129-Pi4-RC68)** | **[Source of this version](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/tree/v1.129-Pi4-RC68)** | **[Installing](docs/INSTALL_RC68.md)**

| Part | Version |
|---|---|
| EMU68AGA Bare Metal (our software) | 1.129-Pi4 RC68, 2 January 2027 |
| Emu68, the processor | **26.0**, by Michal Schulz and contributors |
| AGA-Storm, the chipset | **1.129**, selected parts, by Astair86 |
| PowerPC | from Emu68 26.0, `powerpc.library` 17.15 |

**New since RC64**

- **Check for updates**: F12 > System > **Check for updates** looks for a newer version here on GitHub, shows what is new and can
  install it. It looks only when you ask. The download is checked against GitHub's checksum, your old kernel stays on the card, and
  `config.txt` is kept as `config.before-update.txt`. It needs AmigaOS with a network connection and AmiSSL 5.
- **Two joysticks on the GPIO pins**: plain 9-pin joysticks wired to the Pi, with up to three buttons. Switch them on in
  F12 > Controllers. Wiring: [GPIO joysticks](docs/GPIO_JOYSTICKS.md).
- **Hard disk files**: a page of their own in the menu, with a write-protect switch and eject for each .hdf.
- **A larger menu window**.

**Fixed since RC64**

- **Neptune**: a Neptune setup saved on another machine no longer makes it drop the Pi's USB controller and lock up.
- **PAL/NTSC, Shape and Look** are right from power-on, not only after a warm reset. Your saved picture settings also win over
  those a start-up script sets.

**Fixed in RC64**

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

**New in RC64**

- **Early Startup**: press Ctrl + Shift + F12 just after a reset, or choose F12 > Start-up > **Early Startup menu**. Before, the
  keys counted only in the moment before AmigaOS started.
- **Save for this game** keeps the picture settings for each WHDLoad game, without agaboot.
- **Wired Xbox 360 pads**.

**What came with RC53**

- **PowerPC** for WarpOS programs, on a processor core of its own. No extra library to install; switch in the menu.
- **F12 menu** in Amiga style, over games and RTG screens, with mouse, keyboard or gamepad, and it can keep its settings.
- **Bluetooth** for Xbox-type gamepads (Bluetooth LE).
- **USB drives**: floppy images, .hdf drives, 0x76 partitions, and starting AmigaOS from a folder on the drive.
- **Save states** for WHDLoad games, pause, and safe switching off.

This version runs on our own hardware. What still needs reports from testers is in the
[release notes](RELEASE_NOTES_v1.129-Pi4-RC68.md) and the [known issues](KNOWN_ISSUES.md).
How to build it is in [docs/BUILD_1.129-Pi4-RC68.md](docs/BUILD_1.129-Pi4-RC68.md).

### Keys

| Key | What it does |
|---|---|
| F12 or Ctrl + F9 | The menu, with Neptune on too |
| F12 at power-on | The menu before AmigaOS starts: Kickstart and start-up drive |
| Ctrl + Shift + F12 just after a reset | Early Startup |
| Shift + F12, or Pause | Stops the Amiga, and goes on |
| Ctrl + Left Shift + F1 to F4 | Disk 1 to 4 into DF0 |
| Ctrl + Amiga + Amiga, or Ctrl + Left Alt + F11 | Resets the Amiga |
| Ctrl + Left Shift + F11 | Restarts the Pi |

## The source in this repository

The complete source of 1.129-Pi4 RC68 is under its
[tag](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/tree/v1.129-Pi4-RC68). The `machine` folder on this page is
the older R101 source, with its notes in [RELEASE_README.md](RELEASE_README.md). Installing with CaffeineOS, and
`VideoCore.card` for RTG: [docs/CAFFEINEOS_INSTALL.md](docs/CAFFEINEOS_INSTALL.md).

## Other versions

- [Raspberry Pi 3](https://github.com/futureretrofusion/EMU68AGA-Bare-Metal)
- [Raspberry Pi 5](https://github.com/futureretrofusion/EMU68AGA-Pi5-Bare-Metal)

## Contributors and testers

- **Balfourd**: USB testing on the Pi 3 and Pi 4
- **D Vogel**: AGS bare metal testing
- **Gennaro gtv3000**: kernel and USB joypad testing
- **RetroPsyche**: PiStorm and TheA1200 testing

Thank you all for your help with EMU68AGA.

## Credits and licences

This build depends on the original work of **Emu68** by Michal Schulz and contributors and **AGA-Storm** by Astair86. Please
support them: [Emu68](https://github.com/michalsc/Emu68), [AGA-Storm](https://astair86.itch.io/aga-storm).

The AGA-Storm chipset code is GPL-2.0-only and Emu68 is MPL-2.0. UAE, E-UAE and WinUAE notices stay in the source. See
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), [machine/LICENSE](machine/LICENSE) and
[machine/Emu68/LICENSE](machine/Emu68/LICENSE).

No Kickstart ROM, AmigaOS software, games or disk images are distributed here.
