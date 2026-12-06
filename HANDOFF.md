# Handoff

> Starting point for the next session. **Overwrite this whole file** at the end of each round, with no history: the history lives in git.

**Current phase:** 4, Hardening and optimization (`ROADMAP.md` §4), in progress

## Done this round
- Single instance (decision 10): named mutex `Local\resmonl-{GUID}` before `config_load`; a second launch posts `WM_APP_SHOW` to the existing window (shows/restores it, brings it to the front) and exits. Tested: hidden, minimized and 3 launches at once always leave one process; user confirmed that a real launch brings the window back from the tray to the front
- Testing note: this shell's `FindWindow` doesn't see resmonl's window (isolated desktop); use `(Get-Process resmonl).MainWindowHandle`
- Version 1.0.0 released (tag `v1.0.0`, asset `resmonl-1.0.0-win64.zip`); `.exe` at 63.0 KB (62 976 bytes)

## Next step
1. Phase 4: 24 h test (handles/GDI/RAM, now with the tray icon), 10 min CPU measurement (with and without PDH), edge cases (sleep, USB NIC/disk plugged and unplugged, no GPU)
2. Test at DPI ≠ 100 % (20/24/32 px icon) and with a real monitor change
3. Confirm on a real sign-in that resmonl starts by itself and that the icon shows up even if Explorer starts later

## Open items / blockers
- User: check the values against Task Manager (±5 %), including commit
- Disk filter tested only with one internal NVMe: plug in a USB disk and run `build\resmonl-probe.exe 2`
- Visible CPU (0.21 %) at the edge of the 0.2 % target: confirm in the long measurement
- Languages: es/de/fr/it translations not reviewed by native speakers; automatic detection only validated on pt-BR
- Code comments are still in Portuguese
