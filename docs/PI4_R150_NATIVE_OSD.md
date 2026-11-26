# R150 Native Pi4 OSD

Restores the Pi3 RC13 Ctrl+Alt+F12 convention in the Pi4 boot keyboard handler (either Ctrl/Alt). One toggle per F12 press, even if modifiers arrive after F12. USB CPU1 queues host menu events; the display core consumes them on native completed non-woven frames. Up/down select; left/right change; Enter advances a value or closes; Esc closes. Menu input is consumed and releases balanced. Native display loss closes the menu. Existing LShift+Ctrl+F11 hard reset is untouched.

Settings: look, scale, zoom, PAL scanlines, scan shape, horizontal/vertical Sharp softness, CRT mask. No save-state, profile, floppy or frame-rate controls yet. Not a pause menu; game continues. RTG desktop and woven interlace excluded to avoid writing into an active framebuffer. Reuses RC13 font, not its HVS layout. Test hardware hotkey and navigation, no debug overlay, RTG return and subsequent launch, wheel and keyboard.

Host test: tests/test_pi4_r150_osd_hotkey.c.
