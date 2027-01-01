# Installing 1.129-Pi4 RC64

You need a working SD card for EMU68AGA or CaffeineOS on a Raspberry Pi 4.

1. Back up `config.txt`, and leave the kernel you use now on the card.
2. Copy `emu68-pi4-v1.129-rc64.img` to the FAT partition of the card.
3. In the `[pi4]` part of `config.txt`, change the `kernel=` line, and check the others:

```
[pi4]
arm_64bit=1
kernel=emu68-pi4-v1.129-rc64.img
initramfs YOUR_KICKSTART.rom followkernel
gpu_mem=32
hdmi_force_hotplug=1
hdmi_drive=2
hdmi_group=1
hdmi_mode=19
```

`hdmi_mode=19` is 1280 x 720 at 50 Hz. The menu saves its settings without an overlay line.

4. `cmdline.txt` holds `frf_virtual_aga=1`. Add `ppc=off` to the same line to start without the PowerPC.

**To go back,** put the old name in the `kernel=` line again.

## Which Kickstart

We recommend the 2 MB CaffeineOS ROM with the CaffeineOS system it belongs to. It is what this version is developed with, and it
has the FAT32 file system in it, which starting from a USB folder needs. With Kickstart 3.1 (A1200) the
PowerPC no longer crashes at start-up in our emulator test, but that is not confirmed on a real Pi yet: if it does, use `ppc=off`. We do not supply any ROM.

## RTG

Picasso96 needs AGA-Storm's own version of `VideoCore.card`, not the unchanged official one: with that, AGA-Storm's author saw the
native picture freeze. It comes with [AGA-Storm](https://astair86.itch.io/aga-storm). How to copy it is in
[CAFFEINEOS_INSTALL.md](CAFFEINEOS_INSTALL.md).
