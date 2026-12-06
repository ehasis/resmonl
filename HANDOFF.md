# Handoff

> Starting point for the next session. **Overwrite this whole file** at the end of each round, with no history: the history lives in git.

**Current phase:** 4, Hardening and optimization (`ROADMAP.md` §4), in progress

## Done this round
- Compact mode (decision 11): "Compact mode" menu item / `Compact` in the `.ini`; one card with a flowing legend and overlapping lines (CPU, memory, disk active %, network ↓↑ on auto-scale, GPU). Toggling switches the window between 420 and 150 logical px tall (minimum 220 / 120)
- Tested: rendering at 160, 300 and 420 px wide; 7 toggles through the real menu with GDI/USER constant (30/4); `resmonl` CPU at 0.03 % with PDH on
- `.exe` at 65.0 KB (66 560 bytes, +3.5 KB)

## Next step
1. User: try compact mode in daily use (readability of 6 overlapping lines; whether the window should remember a separate height per mode)
2. Phase 4: 24 h test (handles/GDI/RAM, with the tray icon), 10 min CPU measurement (with and without PDH), edge cases (sleep, USB NIC/disk plugged and unplugged, no GPU)
3. Test at DPI ≠ 100 % (20/24/32 px icon) and with a real monitor change; confirm autostart on a real sign-in

## Open items / blockers
- User: check the values against Task Manager (±5 %), including commit
- Disk filter tested only with one internal NVMe: plug in a USB disk and run `build\resmonl-probe.exe 2`
- Visible CPU (0.21 %) at the edge of the 0.2 % target: confirm in the long measurement
- Languages: es/de/fr/it translations not reviewed by native speakers (new string: `S_MENU_COMPACT`)
- Code comments are still in Portuguese
