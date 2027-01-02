# Building 1.129-Pi4 RC68

You need an AArch64 **big-endian** GCC (the published build used Arm GNU Toolchain 15.3.Rel2, `aarch64_be-none-linux-gnu`),
CMake and Emu68's usual build tools. From the root of the source of this version:

```sh
cmake -S machine/Emu68 -B build \
  "-DCMAKE_TOOLCHAIN_FILE=$PWD/machine/Emu68/toolchains/aarch64_be-arm-gnu.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DTARGET=raspi64 \
  -DVARIANT=pistorm-classic \
  "-DAGA_PISTORM=$PWD/machine" \
  -DAGA_PI3=OFF \
  -DEMU68_SKIP_FIRMWARE=ON \
  -DEMU68_SKIP_PPC_ROM=ON \
  -DFRF_VIRTUAL_AGA=ON \
  -DFRF_RTG_HANDOFF=ON \
  -DFRF_SNAP_DEV_CAPTURE=ON \
  -DFRF_USB_HOST=OFF \
  -DFRF_NET_Z2_BRIDGE=ON \
  -DFRF_PI4_XHCI_HID=ON \
  -DFRF_PI4_USB_MASS_RO=ON \
  -DFRF_PI4_USB_MASS_RW=ON \
  -DFRF_PI4_USB_MASS_MULTI=ON \
  -DFRF_PI4_RDB_WRITE_EXPERIMENTAL=ON \
  -DFRF_PI4_NATIVE_HOTPLUG_EXTERNAL=ON \
  -DFRF_PI4_MOUSE_REPORT_PROTOCOL_EXPERIMENTAL=ON \
  -DFRF_PI4_SAFE_VL805_NOTIFY=ON \
  -DFRF_PI4_BT=ON \
  -DFRF_RELEASE_QUIET=ON \
  -DFRF_BOOT_POST=ON
cmake --build build -j8
gzip -dc build/Emu68.img.gz > emu68-pi4-v1.129-rc68.img
```

The Amiga programs inside the kernel are included ready-made. Their sources are in `amiga/usbmass` and `amiga/usbfolder`;
their `build.sh` needs `m68k-amigaos-gcc`
and, for `update.c`, the AmiSSL 5 SDK.

`firmware_ps32_bcm2712.bin.gz` of Emu68 26.0 is left out: its licence covers official Emu68 only. It is for a Raspberry Pi 5
on a PiStorm32, which this version is not for.
