# R159B Bluetooth HID foundation (development only)
Based on the report mapping approach in Astair86 AGA-STORM 1.124 arm/aga_bt.c.
The donor ARM module receives an already paired BTH2 block from the AmigaOS
agaboot task over DFF1F2, then takes ownership of PL011 H4 during a game. It is
not an independently pairing bare-metal driver. The FRF report adapter does
not use that guest pointer or hardware ownership scheme. It is not yet wired
to the native input producer, and must not be advertised as functioning Bluetooth.

Next: audit UART/pinmux/firmware setup and HCI ownership; establish bounded
H4 transport on CPU1; parse HID descriptors into the checked field format;
add pairing and bonds with explicit user control; maintain separate device
state and arbitrate USB versus Bluetooth, including clearing only the
disconnected device's state. Never use USB release to clear an unrelated
Bluetooth controller. Test BLE and classic HID separately. Audio A2DP/SBC
is independent and remains deferred.

Upstream 1.124 wrapper change checks AGA_INPLACE in addition to AGA_CHIPREV
before invoking SANDBOX OFF. FRF already runs its own explicit entry/leave
without ENV gates. Do not replace FRF's allocation and detach protocol with
the physical PiStorm wrapper. Upstream screenshots require a kernel-held
RGB capture/copy protocol that FRF does not yet implement. Screenshot icons
alone do not make screenshots work. The donor per-game picture patch
requires its agaboot picture profile subsystem; FRF must implement its own
or port the dependencies selectively. Physical serial/IRQ forwarding is
not suitable for the standalone virtual chipset.
