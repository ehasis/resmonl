# Resource Monitor Lite (resmonl)

Ultra-light resource monitor for Windows: a compact window with 5 live graphs (CPU, memory, disk, network and GPU), in plain C Win32 + GDI.

## Start here
1. Read `HANDOFF.md`: the handoff from the last round (what was done and the next step).
2. Check `ROADMAP.md` for scope, architecture, phases, targets and risks. It is the source of truth for scope.

## When closing a round
- **Rewrite `HANDOFF.md` in full**: current phase, what was done this round, the next step and open items. No history, and short (≤ 20 lines).
- Tick the completed checkboxes in `ROADMAP.md`.
- If a scope decision changes, update `ROADMAP.md` §1 (decisions) or §8 (backlog).

## Project rules
- **Lightness above all.** Respect the targets in `ROADMAP.md` §2 (exe ≤ 150 KB, private bytes ≤ 12 MB, working set ≤ +12 MB over the empty window, CPU ≤ 0.2 %, sample ≤ 2 ms). Before adding any dependency, feature or allocation, ask what it costs.
- Windows 10 1809+ / 11 only. No frameworks (Qt, wxWidgets, ImGui, .NET): only Win32 + GDI + PDH + iphlpapi.
- C (or "C-like" C++: no exceptions, no RTTI, no STL).
- One UI thread (plus the PDH init thread, which ends by itself); zero dynamic allocation after initialization (exception: the PDH array buffer, which only grows); persistent GDI objects created once (recreated only when the DPI changes). Exception: the tray HICON (`tray.c`), created and destroyed in the same call and only when the image changes; the GDI/USER handle count must stay constant during continuous running.
- To inspect the window: `PrintWindow(hwnd, dc, 2)` via PowerShell/Add-Type (`SetForegroundWindow` + `CopyFromScreen` captures the wrong window).
- To test the UI: `mouse_event`/`keybd_event`/`SetCursorPos` via Add-Type. Popup menus don't show up in `PrintWindow`: use `CopyFromScreen` with the window at `TopMost=1`. The tray icon starts hidden under the Windows 11 "^" arrow, and the flyout closes between commands: to test, create `IsPromoted=1` (DWORD) in resmonl's entry under `HKCU\Control Panel\NotifyIconSettings` and remove the value at the end. During tests the `.ini` gets overwritten: it is `build\resmonl.ini` if it exists, otherwise `%APPDATA%\resmonl\resmonl.ini`. Back it up first and restore the original state at the end (including deleting the `%APPDATA%` one if it didn't exist).
- PDH: always use `PdhAddEnglishCounterW`, because counter names are localized (pt-BR). PDH costs ≈ 9 MB and about 2 s at init, as a fixed cost (measured); this was accepted to keep the code simple.
- PDH is only used for GPU/VRAM; disk comes from `IOCTL_DISK_PERFORMANCE` (`disk.c`), always on. `ShowGpu=0` in the `.ini` (formerly `UsePdh`, still read as a fallback; or "Show ▸ GPU" in the menu) turns PDH off. `pdh.dll` is still imported statically (that is cheap); the cost is in the catalog, loaded on the first `PdhAdd*Counter`.
- Keep things simple: between a complex optimization and raising the target, the user prefers raising the target.
- v1 scope = aggregate totals only + basic settings + tray icon (CPU, memory and disk bars). Backlog items (minimize to tray, alerts, CSV, per-process metrics...) are **not** added without an explicit decision from the user.

## Build
- Toolchain: **LLVM-MinGW** (clang + lld + windres, UCRT), installed via winget and on the PATH. MSVC is not installed.
- `build.bat [release|debug]` produces `build\resmonl.exe`. From PowerShell, call it with the absolute path: `cmd /c C:\IA\resmonl\build.bat`.
- `build.bat probe` produces `build\resmonl-probe.exe [samples] [interval_ms]`, a console tool that prints the samples, the cost per collector and the private bytes.
- `_WIN32_WINNT=0x0A00`, `UNICODE` and `WIN32_LEAN_AND_MEAN` are defined in `build.bat`, not in the sources.
- `resmonl-probe [n] [ms] [nopdh]` also lists the `PhysicalDrive`s and says which ones count toward the disk total.
- iphlpapi on MinGW: include `<winsock2.h>` and `<ws2ipdef.h>` **before** `<iphlpapi.h>`; without that, `MIB_IF_ROW2`/`GetIfTable2` don't show up.
- To check the dependencies: `llvm-objdump -p build\resmonl.exe | Select-String "DLL Name"`. Only system DLLs and `api-ms-win-crt-*` may appear.
- After each relevant build, measure the `.exe` size and note it in `HANDOFF.md` if it changes significantly.
- To edit docs, prefer the Edit tool. In Python scripts, `\r` inside strings becomes a carriage return (it has already corrupted `build\resmonl.ini` and `ROADMAP.md`). In Bash, `cmd //c build.bat` can't find the `.bat`: build from PowerShell and don't chain edits after a build that may fail.
- RAM measurement: `Get-Process resmonl` (WorkingSet64 / PrivateMemorySize64). PDH counter names are in pt-BR on this machine.

## Conventions
- Documentation (`*.md`) in English; identifiers in the code in English. Code comments are still in Portuguese.
- UI text is never hard-coded: every visible string goes into `src/lang.c` (a `StrId` in `lang.h` and the translation in every table: pt, en, es, de, fr and it) and is read with `tr(id)`. Proper names (CPU, GPU, "Resource Monitor Lite") and the language names in the submenu are not translated.
- Small commits, per phase or deliverable.
