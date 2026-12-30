# Known issues of 1.129-Pi4 RC53

This is an experimental version. What has and has not been tested is in the [release notes](RELEASE_NOTES_v1.129-Pi4-RC53.md).

- **Neptune** (the USB system in the CaffeineOS ROM) is off by default. With it on, our USB does not take over in games on the
  Pi 4 yet, and the menu key in AmigaOS is **F11**, not F12.
- **PowerPC** is on at power-on. Only WarpOS programs use it. Save states are not available while it is on.
- **Kickstart 3.1** with the PowerPC on crashed at start-up in the emulator test of the Pi 3 version. Put `ppc=off` in `cmdline.txt`.
- **Save settings** needs `dtoverlay=emmc,unit0=rw` in the `[pi4]` part of `config.txt`.
- **Greaseweazle** is not in this kernel, and USB MIDI has not been checked on the Pi 4.
- WHDLoad compatibility varies by game and demo.
