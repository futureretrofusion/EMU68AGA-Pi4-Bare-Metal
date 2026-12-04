# R161 FAT32 + RDB write hotfix

Source baseline: R159J commit 92adcf0, without R160 multi-HID changes.
User reports latest Pi4 USB0: FAT32 unexpectedly write protected.

## Confirmed root cause
In frf_pi4_usb_mass_multi.c, enabling FRF_PI4_RDB_WRITE_EXPERIMENTAL
selected an if/else branch granting writes only to RDB-verified LUNs,
and disabled the historical write permission for USB0 non-RDB media.
The guest usbmass.device v0.8 uses FRF_UM_UNIT_WRITE per media, correctly
reporting write protection despite valid READ10 operations.

A separate capability bug computed PI4W only from physical unit0.
If physical unit0 is an empty reader slot, the guest sees PI4R even
when remapped RDB LUN1 has its own WRITE permission.

## Fix
- Independent USB0 non-RDB write permission after successful RDB scan.
- Independently grant RDB writes only to RDSK-confirmed units, when
  experimental RDB write macro is enabled.
- Keep secondary non-RDB LUNs RO and empty reader slots protected.
- PI4W reflects any writable ready unit, while guest still checks
  the flag on every targeted physical LUN.
- No modifications to HID, xHCI scheduling, splash/POST, boot timing,
  RTG/AGA or 68k usbmass.device.

## Tests completed
Host regression linking actual ARM mass-storage source with ASAN+UBSAN:
USB0 FAT32 write and RDB LUN1 write both succeed, correct physical
host/LUN/LBA, second FAT host stays read-only, empty LUN0 write blocked,
PI4W reflects remapped RDB LUN1, PFS3 CHECK CONDITION retries recover.
Full ARM64 big-endian Pi4 pistorm-classic build: PASS.
Kernel size 6656032 bytes.
SHA256 b863bc7f33a8ea8534b233527183ce332567cb078687d1f5d9d2d4fb77369bbf

## SD deployment
Verified FAT32 /dev/sdg1 (EMU68 1.1GB) and untouched Amiga RDB
/dev/sdg2 (105.4GB).
Installed under distinct emu68-pi4-r161-fat32-rdb-rw-HOTFIX.img,
selected only Pi4 kernel config, preserved R159J image and Pi3/Pi5
settings. Hashes verified. SD safely unmounted.

## Still pending
Actual Pi4/Pi400 FAT32 file create/readback/delete, RDB physical
write, hub/gamepad/boot-time regression checks. Do NOT claim stable
until physical confirmation.

Rollback:
[pi4] kernel=emu68-pi4-r159j-lower-post-TRIAL.img
