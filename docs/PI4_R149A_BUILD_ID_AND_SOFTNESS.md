# R149A — generated POST identity and Sharp H/V softness

The single release manifest is `machine/FRF_RELEASE`. Update its release line for a new release; both POST renderers use the generated identity without edits. The always-run build target resolves the actual HEAD and marks tracked changes with *, obtains UTC build date, and checks release-named Pi4 branches against the manifest. Detached builds use the manifest. Source exports without Git use NO-GIT. The header is only rewritten when metadata changes. The firmware POST uses compile flags for the storage support label and retains the existing minimum two-second hold and live hardware counts.

This is a selective 1.123 port, not a full upstream replacement. Sharp softness H/V requests use the standalone display control word $5D80 | (level/10 << 2) | axis (0 H, 1 V). The request is consumed on a completed frame. Default 0% keeps existing area/nearest kernels. Native HDMI/RTG ownership, scanline levels, triple buffering and RGB output are not replaced. No change to source timing, CPU, USB or RDB drivers.

Frame-rate reduction is deliberately excluded from R149A: dropping display presents while cycling three zero-copy pages could overwrite a currently scanned page. A subsequent stage must implement a rate policy that preserves framebuffer ownership, Copper/Blitter timing and HAM6 delivery before enabling the control. RTG VSync and Amiga-side GUI integration are also outstanding.

Host test: gcc -std=c11 -O2 tests/test_pi4_r149a_softness.c -o /tmp/r149a_soft && /tmp/r149a_soft.
Hardware validation: cold boot, POST identity and counts, both mice, RDB/PFS3, Workbench RTG handoff, 720p50/scanlines/integer scaling, H/V filter adjustments and 0% restore.
