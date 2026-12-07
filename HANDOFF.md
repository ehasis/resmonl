# Handoff

> Starting point for the next session. **Overwrite this whole file** at the end of each round, with no history: the history lives in git.

**Current phase:** 4, Hardening and optimization (`ROADMAP.md` §4), in progress

## Done this round
- Compact mode (decision 11): one card with a flowing legend and overlapping lines; each mode remembers its own height (`H` / `HCompact`)
- "Show" submenu (decision 12) in place of "Show GPU": CPU, Memory, Disk, Network, GPU (`ShowCpu`/`ShowMemory`/`ShowDisk`/`ShowNetwork`, GPU = `ShowGpu`, formerly `UsePdh`, migrated on save); the last visible item is grayed out
- Memory card label shortened to "Mem" ("Mém" in fr; de keeps "Speicher"); the Show menu and the tooltip keep the full name
- Tested through the real menu: toggling compact (7×, GDI/USER constant), height per mode across restarts, hiding CPU, grayed last item, compact with memory + network only
- Version 1.1.0 (tag `v1.1.0`, asset `resmonl-1.1.0-win64.zip`); `.exe` at 66.0 KB (67 584 bytes)

## Next step
1. User: try compact mode and the Show menu in daily use (readability of the overlapping lines)
2. Phase 4: 24 h test (handles/GDI/RAM, with the tray icon), 10 min CPU measurement (with and without PDH), edge cases (sleep, USB NIC/disk plugged and unplugged, no GPU)
3. Test at DPI ≠ 100 % (20/24/32 px icon) and with a real monitor change; confirm autostart on a real sign-in

## Open items / blockers
- User: check the values against Task Manager (±5 %), including commit
- Disk filter tested only with one internal NVMe: plug in a USB disk and run `build\resmonl-probe.exe 2`
- Visible CPU (0.21 %) at the edge of the 0.2 % target: confirm in the long measurement
- Languages: es/de/fr/it translations not reviewed by native speakers (new: `S_MENU_COMPACT`, `S_MENU_SHOW`, `S_MEMORY_SHORT`)
- Code comments are still in Portuguese
