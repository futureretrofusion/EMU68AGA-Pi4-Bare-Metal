# R151A — save-state foundation (not a playable save-state release)

Source basis: AGA-STORM 1.123 core/src/snapshot.c and tools/agaboot/state.c. The upstream ARM runtime assumes physical PiStorm CIA/bus access, WHDLoad's startup allocation baseline, explicit CPU block-boundary snapshot interrupts and core3 hold. Standalone Pi4 needs a separate lifecycle and exact virtual CIA state, not physical register replay.

Implemented: bounded versioned chipset state save/validate/load, accidental corruption rejection, no saved host addresses, preserve callbacks, live triple buffers and disk controller, republish atomic beam and IRQ. Portable PackBits codec derived from upstream with strict bounds and independent FRF file magic (not yet connected to Amiga file I/O). Internal state only, no untrusted-file restore; both cores must be quiesced. No runtime OSD save/load, CPU/JIT restore, virtual CIA, RAM restore, or persistent files enabled. No guest RAM or RDB changes. The snapshot API is compiled in the core source but may be eliminated from the kernel by linker GC until a runtime consumer is added.

Next: precise WHDLoad lifecycle / guest allocation registration, validate game-only memory and slave identity; core0 dispatch capture + bounded core3 hold and virtual CIA/clock state; inhibit disk/USB writes and verify mapping; CPU and memory restore with JIT invalidation and HVS resync; then four slots and Amiga-side atomic file persistence inside game drawers. Gate off until verified.

Tests: real portable core replay after restore, pointer preservation and invalid images; packed codec roundtrip with malformed input rejection.
