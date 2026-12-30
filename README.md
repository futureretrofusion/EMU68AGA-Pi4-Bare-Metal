<p align="center">
  <img src="assets/EMU68AGA_Pi4_README_Banner.webp" alt="EMU68AGA Baremetal Pi4 splash banner" width="100%">
</p>

# EMU68AGA Bare Metal — Raspberry Pi 4

**Future Retro Fusion | Standalone bare-metal Amiga/AGA system for the Raspberry Pi 4**

It integrates Emu68 and the AGA-Storm (formerly AGA-PiStorm) virtual chipset with our own USB, Bluetooth and menu for the Pi 4.
No Amiga and no PiStorm adapter are needed, and there is no Linux under it.

## Latest version: 1.129-Pi4 RC53 (experimental)

> **This is an experimental test version.** Expect faults, keep a backup of your SD card and keep your old kernel to go back to.
> We need people to test it: please
> [report what works and what does not](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/issues).

**[Download the kernel](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/releases/tag/v1.129-Pi4-RC53)** | **[Source of this version](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/tree/v1.129-Pi4-RC53)** | **[Installing](docs/INSTALL_RC53.md)**

| Part | Version |
|---|---|
| EMU68AGA Bare Metal (our software) | 1.129-Pi4 RC53, 30 December 2026 |
| Emu68, the processor | **26.0**, by Michal Schulz and contributors |
| AGA-Storm, the chipset | **1.129**, selected parts, by Astair86 |
| PowerPC | from Emu68 26.0, `powerpc.library` 17.15 |

**What is new**

- **PowerPC** for WarpOS programs, on a processor core of its own. No extra library to install; switch in the menu.
- **F12 menu** in Amiga style, over games and RTG screens, with mouse, keyboard or gamepad, and it can keep its settings.
- **Bluetooth** for Xbox-type gamepads (Bluetooth LE).
- **USB drives**: floppy images, .hdf drives, 0x76 partitions, and starting AmigaOS from a folder on the drive.
- **Save states** for WHDLoad games, pause, and safe switching off.

The test version before it, RC52, starts and runs on a real Pi 4; RC53 adds a fix for the F12 menu in games. The single
features still need reports from testers: see the
[release notes](RELEASE_NOTES_v1.129-Pi4-RC53.md) and the [known issues](KNOWN_ISSUES.md).
How to build it is in [docs/BUILD_1.129-Pi4-RC53.md](docs/BUILD_1.129-Pi4-RC53.md).

### Keys

| Key | What it does |
|---|---|
| F12 or Ctrl + F9 | The menu (**F11** in AmigaOS with Neptune on) |
| F12 at power-on | The menu before AmigaOS starts: Kickstart and start-up drive |
| Ctrl + Shift + F12 at power-on | Early Startup |
| Shift + F12, or Pause | Stops the Amiga, and goes on |
| Ctrl + Left Shift + F1 to F4 | Disk 1 to 4 into DF0 |
| Ctrl + Amiga + Amiga, or Ctrl + Left Alt + F11 | Resets the Amiga |
| Ctrl + Left Shift + F11 | Restarts the Pi |

## The source in this repository

The complete source of 1.129-Pi4 RC53 is under its
[tag](https://github.com/futureretrofusion/EMU68AGA-Pi4-Bare-Metal/tree/v1.129-Pi4-RC53). The `machine` folder on this page is
the older R101 source, with its notes in [RELEASE_README.md](RELEASE_README.md). Installing with CaffeineOS, and
`VideoCore.card` for RTG: [docs/CAFFEINEOS_INSTALL.md](docs/CAFFEINEOS_INSTALL.md).

## Other versions

- [Raspberry Pi 3](https://github.com/futureretrofusion/EMU68AGA-Bare-Metal)
- [Raspberry Pi 5](https://github.com/futureretrofusion/EMU68AGA-Pi5-Bare-Metal)

## Credits and licences

This build depends on the original work of **Emu68** by Michal Schulz and contributors and **AGA-Storm** by Astair86. Please
support them: [Emu68](https://github.com/michalsc/Emu68), [AGA-Storm](https://astair86.itch.io/aga-storm).

The AGA-Storm chipset code is GPL-2.0-only and Emu68 is MPL-2.0. UAE, E-UAE and WinUAE notices stay in the source. See
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), [machine/LICENSE](machine/LICENSE) and
[machine/Emu68/LICENSE](machine/Emu68/LICENSE).

No Kickstart ROM, AmigaOS software, games or disk images are distributed here.
