# Handoff

> Starting point for the next session. **Overwrite this whole file** at the end of each round, with no history: the history lives in git.

**Current phase:** 4, Hardening and optimization (`ROADMAP.md` §4), in progress

## Done this round
- App renamed to **resmonl** (Resource Monitor Lite); `CLAUDE.md` → `AGENTS.md`, `status.md` → `HANDOFF.md`; MIT license
- Interface in 6 built-in languages (decision 9): pt, en, es, de, fr, it in `src/lang.c` (`tr(id)`, one table per language), automatic from the Windows language, "Language" submenu in alphabetical order, `Language` in the `.ini` as a code (`auto`, `pt`, `en`...). Tested: panels in every language (`PrintWindow`, 300 and 160 px), menu in English and live switching from the menu
- `render.c`: the panel value has priority and a label that doesn't fit is cut with "…" (before, "Datenträger"/"Netzwerk" overlapped the value at 160 px)
- Menu regrouped (window, data, Windows integration, app, Exit); "GPU (PDH)" → "Show GPU"; new "About..." item (name, version, author, license, build date; author and license in `version.h`); fixed Exit (its ID clashed with Portuguese)
- All documentation (`*.md`) translated to English
- `.exe` at 63.0 KB (+8.7 KB since 54.3 KB)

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
