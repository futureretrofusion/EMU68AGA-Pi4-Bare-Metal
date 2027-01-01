# Known issues of 1.129-Pi4 RC64

This is an experimental version. What has and has not been tested is in the [release notes](RELEASE_NOTES_v1.129-Pi4-RC64.md).

- **Neptune** (the USB system in the CaffeineOS ROM) is off by default. Our USB taking over in games is new on the Pi 4 and not
  confirmed on a real one yet; if input stops in a game, switch Neptune off in F12 > Start-up.
- **PowerPC** is on at power-on. Only WarpOS programs use it. Save states are not available while it is on.
- **Kickstart 3.1** with the PowerPC on no longer crashes in the emulator test of the Pi 3 version. It is not confirmed on a real Pi
  yet, and WarpOS programs are untested with it. If it crashes, put `ppc=off` in `cmdline.txt`.
- **Clock and temperature** on a Pi with more than 1 GB: fixed in this version, not confirmed on a real one yet.
- **Early Startup** by key has to be pressed after the reset; keys held down since power-on do not count.
- **Greaseweazle** is not in this kernel, and USB MIDI has not been checked on the Pi 4.
- WHDLoad compatibility varies by game and demo.
