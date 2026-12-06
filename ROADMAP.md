# Resource Monitor Lite (resmonl) — Roadmap

An **ultra-light** resource monitor for Windows: a compact window with 5 live graphs (CPU, memory, disk, network and GPU).

## 1. Interview decisions

| # | Topic | Decision |
|---|------|---------|
| 1 | Platform | **Windows only** (10 1809+ / 11) |
| 2 | Interface | **Compact window + tray icon** (tray added by decision 8), no overlay |
| 3 | Stack | **Plain C/C++ Win32**: GDI, no frameworks |
| 4 | Granularity | **Aggregate totals only**, one series per resource |
| 5 | Extras | **Basic settings**: interval, always on top, opacity and position, persisted in an `.ini` |
| 6 | Memory alert | **Commit in the memory panel + alert border** (user decision, 2026-12-03): shows `commit used / limit` (in whole GB, without the word "commit": `69%  ·  10 / 15 GB  ·  19 / 32 GB`); yellow border at warning and red at critical, with the part that triggered it in red. Limits in the `.ini`. The page file read rate (hard faults/s) stays in the backlog |
| 7 | Start with Windows | **Checkable menu item** (user decision, 2026-12-04): `resmonl` value in `HKCU\...\CurrentVersion\Run` (per user, no admin). The state lives in the registry, not in the `.ini`, and respects Task Manager's "Disabled" (`StartupApproved\Run`) |
| 8 | Tray icon | **Three bars, like Task Manager's** (user decision, 2026-12-04; disk was added the same day): CPU (turquoise), memory (RAM %, blue) and disk (% active time, lime green), left to right (4 + 2 + 4 + 2 + 4 px at 16 px), one step per pixel of icon height (16 at 100 % DPI), with ¼-step hysteresis. The memory bar follows the decision 6 alert (yellow/red, the worse of RAM and commit). The icon is only resent to Explorer when the image changes, and the HICON is created and destroyed in the same call (exception to the GDI object rule, see §3; an icon cache was dropped because it would triple the GDI objects). Click shows/hides the window; right-click opens the menu; the tooltip shows the values as text (updated only while the mouse is nearby). `Tray=1` in the `.ini` (default) and a "Tray icon" menu item. Measured cost: +0.3 MB private bytes, +1.5 MB working set, +2 GDI objects, +3.7 KB in the `.exe`; `NIM_MODIFY` ≈ 0.2 to 0.3 ms per change |
| 9 | Languages | **Portuguese (pt-BR), English, Spanish, German, French and Italian, built into the `.exe`** (user decision, 2026-12-04; the last four were added the same day): no external file; one static table per language in `src/lang.c` (`tr(id)`, missing text falls back to English), no allocation. Automatic by default: the Windows UI language if it is one of the six, otherwise English. "Language" submenu with native names in alphabetical order and live switching; `Language` in the `.ini` as the language code (`auto`, `pt`, `en`, `es`, `de`, `fr`, `it`; case-insensitive, unknown value = `auto`). A panel label that doesn't fit (e.g. "Datenträger" at 160 px) is cut with an ellipsis; the value has priority. Since 2026-12-06 the memory card uses a short label (`S_MEMORY_SHORT`: "Mem" in pt/en/es/it, "Mém" in fr, "Speicher" unchanged in de); the Show menu and the tray tooltip keep the full name. Numbers keep the decimal point; `resmonl-probe` (diagnostic tool) stays in Portuguese only. Cost: +6.6 KB in the `.exe` (54.3 → 60.9 KB) |
| 10 | Single instance | **One instance per logon session** (user decision, 2026-12-04): named mutex with a fixed name (`Local\resmonl-{GUID}`), checked before `config_load` so two instances never write the same `.ini`. A second launch finds the window by class, hands it the foreground (`AllowSetForegroundWindow`), posts `WM_APP_SHOW` (shows/restores the window, even when hidden in the tray) and exits. The fixed name also blocks a debug build or a portable copy from another folder. No UI text; cost ≈ 0 (one kernel handle) |
| 11 | Compact mode | **One card with overlapping lines** (user decision, 2026-12-05): "Compact mode" menu item and `Compact` in the `.ini` (default 0). A flowing legend (`label value`, wrapping to the next line when it doesn't fit) over a single graph, one line per resource, no fill. CPU, memory (RAM %), disk (% active time, a new 120-point ring) and GPU on 0–100 %; network (↓ and ↑) on the same auto-scale as its panel. The memory alert (decision 6) draws the border around the card; the RAM value turns red at critical. Each mode remembers its own height (`H` and `HCompact` in the `.ini`, physical px; default 420 / 150 logical px, minimum 220 / 120); toggling keeps the width and the top-left corner. Cost: +3.5 KB in the `.exe`, +0.5 KB static, 0 GDI objects |
| 12 | Visible indicators | **"Show" submenu** (user decision, 2026-12-06), in place of "Show GPU": CPU, Memory, Disk, Network and GPU, each checkable. GPU maps to `ShowGpu` (the former `UsePdh`, read as a fallback and replaced on the next save; turning it off unloads the query); the others are `ShowCpu`, `ShowMemory`, `ShowDisk`, `ShowNetwork` in the `.ini` (default 1). Hidden panels give their height to the others (the window size doesn't change); in compact mode they leave the legend and the graph. The last visible indicator is grayed out, so the window is never empty. Collection doesn't change (the tray icon and tooltip still use CPU, memory and disk). The memory alert border only shows with memory visible. Cost: +1 KB in the `.exe` |

**Out of scope for v1:** minimize to tray, alerts (except the memory one, decision 6), CSV log, choosing disk/NIC, per-core, per-device or per-process metrics, Linux and macOS (see the [Backlog](#8-backlog-post-v1)).

## 2. Lightness targets (acceptance criteria)

| Metric | Target | How to measure |
|---|---|---|
| `.exe` size | ≤ 150 KB | file size |
| **Private bytes (main metric)** | ≤ 12 MB | `(Get-Process resmonl).PrivateMemorySize64` |
| Working set increase | ≤ +12 MB over the empty window (baseline: 11.7 MB) | `(Get-Process resmonl).WorkingSet64` minus the baseline |
| Total working set | informational only, not a target | same |
| Average CPU @ 1 s | ≤ 0.2 % of one core (cost per sample ≤ 2 ms) | `typeperf "\Process(resmonl)\% Processor Time"` for 10 min |
| CPU minimized | ≈ 0 % (no painting) | same |
| Wakeups/s | 1 per interval, no extra polling | Windows Performance Recorder (optional) |
| Dependencies | no DLL outside the system | `llvm-objdump -p build\resmonl.exe` |
| Handles / GDI objects | stable over 24 h (no leaks) | Task Manager (GDI/Handles columns) |

> **Light mode (`ShowGpu=0`, formerly `UsePdh`):** only the GPU has no value (disk hasn't used PDH since 2026-12-03); the app sits at ≈ 1.5 MB private bytes and ≈ 8.1 MB working set (with `ImmDisableIME`; before, 2.0 MB and 12.4 MB). With PDH: 10.7 MB and 17.8 MB.
>
> **Why there is no total working set target:** an **empty** Win32 window already has about 11.7 MB of working set on Windows 11, almost all of it shared pages from user32, gdi32, DWM and text services, which the app doesn't control. So the main metric became private bytes, and the working set is measured as an increase over the Phase 0 baseline (user decision, 2026-12-03). A good part of that baseline was the Text Input Framework (`textinputframework`, `CoreUIComponents`, `CoreMessaging`, `wintypes`, `OLEAUT32`...), which `ImmDisableIME(-1)` avoids: resmonl with the call stays below the 11.7 MB of the empty window without it.
>
> **Targets revised in Phase 1 (user decision: "keep it simple; the target can go up"):** PDH has a fixed cost of **≈ 9 MB of private bytes and 1.6 to 2.9 s** on the first `PdhAdd*Counter`, whatever the counter (loading the counter catalog). Measured in `resmonl-probe`: 10.8 MB of private bytes and an average cost per sample of 1.46 ms (maximum 1.9 ms). The PDH-free alternative (`IOCTL_DISK_PERFORMANCE` + `D3DKMTQueryStatistics`, no header in MinGW) was dropped for complexity and is in the backlog.

## 3. Architecture

```
┌───────────────────────── resmonl.exe (1 thread) ────────────────────────┐
│                                                                         │
│  WM_TIMER (interval N, SetCoalescableTimer)                             │
│     │                                                                   │
│     ▼                                                                   │
│  sample_all() ──► collectors/                                           │
│     │               cpu.c   GetSystemTimes            (no PDH)          │
│     │               mem.c   GlobalMemoryStatusEx      (no PDH)          │
│     │               net.c   GetIfTable2 (iphlpapi)    (no PDH)          │
│     │               disk.c  IOCTL_DISK_PERFORMANCE    (no PDH)          │
│     │               pdh.c   1 PDH query: GPU + VRAM only                │
│     ▼                                                                   │
│  ring buffers (6 × 120 samples, float) ── static memory (≈ 3 KB)        │
│     │                                                                   │
│     ▼  (only if the window is visible and not minimized)                │
│  InvalidateRect ─► WM_PAINT ─► GDI backbuffer ─► Polyline + text        │
│                                                                         │
│  config.c  GetPrivateProfileString/WritePrivateProfileString (.ini)     │
│  Context menu (right-click) = settings UI                               │
└─────────────────────────────────────────────────────────────────────────┘
```

**Principles:**
- **One UI thread**: collection runs in the message loop itself. The exception is an init thread that only runs `pdh_init` (≈ 2 s), reports with `WM_APP_PDH_READY` and ends.
- **Zero dynamic allocation after initialization**: static buffers and persistent GDI objects created once. Exception: the tray HICON, immutable by nature, is created and destroyed in the same call and only when the image changes; the GDI/USER handle count stays constant (checked in the 24 h test).
- **Cheap APIs first**: PDH only where there is no simple alternative (GPU).
- **Don't paint what nobody sees**: with the window minimized or occluded, collection goes on and painting stops.

### 3.1 Data sources

| Resource | Source | Displayed value | Notes |
|---|---|---|---|
| CPU | `GetSystemTimes` (idle/kernel/user delta) | total % | kernel includes idle, so it has to be subtracted |
| Memory | `GlobalMemoryStatusEx` | % in use + GB used/total + commit used/limit | `ullAvailPhys`; commit = `ullTotalPageFile` − `ullAvailPageFile` (`ullTotalPageFile` is the commit limit) |
| Disk | `IOCTL_DISK_PERFORMANCE` on each `\\.\PhysicalDriveN` (opened with access 0, no admin) | MB/s (sum, graph) + % active (average of 1 − Δidle/Δquery) | internal disks only: SATA/ATA/NVMe/SAS/SCSI/RAID/UFS/SCM bus and not removable (excludes USB/SD/1394, iSCSI/Fibre, VHD/Spaces/Virtual). Validated against PDH: identical values, ≈ 9 µs per sample |
| Network | `GetIfTable2`, sum of `InOctets`/`OutOctets` | ↓/↑ in KB/s or MB/s | by default, keeps only `HardwareInterface && OperStatus == Up` to avoid counting the same traffic twice through VPN/Hyper-V/loopback |
| GPU | PDH `\GPU Engine(*)\Utilization Percentage` | % (like Task Manager) | sum per `engtype_*` and take the **maximum** across engine types |
| VRAM (optional, same query) | PDH `\GPU Adapter Memory(*)\Dedicated Usage` | GB | text only, no graph |

> **Important:** use `PdhAddEnglishCounterW`, because PDH counter names are localized and `PdhAddCounterW` breaks on pt-BR Windows.

## 4. Phases

### Phase 0: Foundation (≈ 0.5 day)
- [x] Repository layout: `src/`, `res/`, `build.bat`
- [x] Toolchain: **LLVM-MinGW (clang + lld, UCRT)**, in C11. MSVC is not installed; the UCRT is part of the system on Windows 10+, so there are still no external DLLs
- [x] Release flags: `-Os -flto -ffunction-sections -fdata-sections -fno-unwind-tables` + link `-s --gc-sections --icf=all`
- [x] Manifest: `PerMonitorV2` DPI-aware, common controls v6, `asInvoker`, UTF-8
- [x] `.ico` icon (16/32/48 px) + `VERSIONINFO`
- [x] `git init` + `.gitignore`

**Measured (Phase 0, empty window):** release `.exe` at 28 KB (≈ 15 KB of it is the icon); 1.6 MB private bytes; 11.7 MB working set, dominated by shared pages from system DLLs (this is the baseline for the working set increase; see §2).

**Deliverable:** empty window that opens and closes; `.exe` measured.

### Phase 1: Collectors (≈ 1.5 days)
- [x] `cpu.c`: `GetSystemTimes`, delta calculation
- [x] `mem.c`: `GlobalMemoryStatusEx`
- [x] `net.c`: `GetIfTable2` + physical interface filter + `FreeMibTable`; handle counter *wrap*/reset (reconnected NIC)
- [x] `pdh.c`: one `PDH_HQUERY` with disk + GPU via `PdhAddEnglishCounterW`; GPU with `PdhGetFormattedCounterArrayW` (per-process instances come and go). **Update (2026-12-03):** disk left PDH and moved to `disk.c` (IOCTL)
- [x] Single interface: `collect_init()` / `collect_sample(Sample *)` / `collect_shutdown()` (`src/collect/collect.h`)
- [x] Separate console tool `build.bat probe` → `build\resmonl-probe.exe [samples] [interval_ms]` (instead of a `--console` mode: the main app carries no diagnostic code)
- [x] Measure the cost of each collector (`QueryPerformanceCounter`): cpu ≈ 0.28 ms, mem ≈ 0.01 ms, net ≈ 0.2 ms, pdh ≈ 1 ms
- [ ] Check the values against Task Manager (±5 %): **pending**, easier to do visually in Phase 2

**Deliverable:** values matching Task Manager (±5 %), total cost per sample ≤ 2 ms (measured: 1.46 ms on average).

### Phase 2: Window and graphs (≈ 2 days)
- [x] Compact window (300×420 logical px; it was 240×330 until 2026-12-03), resizable, with a 160×220 minimum
- [x] 5 stacked panels: label + current value + area/line graph (120 points)
- [x] Backbuffer: `CreateCompatibleBitmap` recreated only when the size changes; painting with `Polyline`/`Polygon` + `BitBlt`
- [x] `WM_ERASEBKGND` returning 1 (no flicker)
- [x] Scales: CPU, memory and GPU fixed at 0–100 %; disk and network auto-scaled (history maximum + 10 %, with floors of 1 MB/s and 64 KB/s; no smooth decay, to keep it simple)
- [x] Network with two series (↓ and ↑) in the same panel
- [x] Palette: default dark theme; series colors based on the Windows 11 Task Manager's: CPU `#2EC9B0` (turquoise; it was `#39B8E3`, changed on 2026-12-04 for being too close to the memory blue: ΔE2000 15.5 → 35.4, and 7.4 → 23.0 with deuteranopia), memory `#5C9EFA`, disk `#85C022`, network `#F5628E` (↓) / `#FBB4C9` (↑), GPU `#DE68F2`
- [x] Respect the DPI (`WM_DPICHANGED`, font via `GetDpiForWindow`); tested only at 100 %
- [x] Suspend painting when minimized (`IsIconic`); history keeps being collected. Occlusion detection was left out, for simplicity
- [x] Drag the window by clicking anywhere (`WM_NCHITTEST` → `HTCAPTION`), useful in borderless mode

- [x] Open the window before PDH: disk and GPU show "…" until `pdh_init` finishes

**Deliverable:** working monitor with the 5 live graphs.

**Measured (Phase 2, real app, 100 % DPI):** 39 KB `.exe`; 11.6 MB private bytes; 23.0 MB working set (+11.3 MB); CPU ≈ 0.21 % visible and ≈ 0.16 % minimized (painting ≈ 0.5 ms/tick). `TotalProcessorTime` resolution is 15.6 ms; the long measurement is left for Phase 4.

### Phase 3: Basic settings (≈ 1 day)
- [x] `resmonl.ini`: if one already exists next to the `.exe` (even empty), it is used (portable mode), falling back to `%APPDATA%` if the folder is read-only. Otherwise, `%APPDATA%\resmonl\resmonl.ini` is used: the app never creates the `.ini` in the `.exe` folder (user request, 2026-12-03)
- [x] Keys: `Interval` (500/1000/2000/5000 ms), `TopMost` (0/1), `Opacity` (40–100 %), `X`, `Y`, `W`, `H`, `Borderless` (0/1, default 1)
- [x] `UsePdh` (0/1, default 0 since 2026-12-03; renamed `ShowGpu` on 2026-12-06, decision 12) + "Show GPU" menu item (formerly "GPU (PDH)"; renamed on 2026-12-04 because "PDH" means nothing to users; since 2026-12-06 it is "Show ▸ GPU", decision 12): with 0, PDH is not loaded and the GPU card disappears (since 2026-12-04; before, it showed "disabled"). The window size never changes: the 4 or 5 cards share the available height (user decision, 2026-12-04) (disk keeps working via IOCTL). Measured: 2.0 MB private bytes (vs. 11.6 MB) and 13.0 MB working set. Turning it off from the menu closes the query, but the catalog only leaves memory on restart (user request, 2026-12-03)
- [x] Context menu (right-click) to change everything, with no dialog and no resource editor. Ordered in groups separated by lines: window, data, Windows integration, app and Exit (user decision, 2026-12-04):
  - ✓ Always on top
  - ✓ Borderless
  - Opacity ▸ 100 / 90 / 80 / 70 / 60 %
  - Show ▸ ✓ CPU / Memory / Disk / Network / GPU (was "✓ Show GPU" until 2026-12-06, decision 12)
  - Interval ▸ 0.5 s / 1 s / 2 s / 5 s
  - ✓ Tray icon
  - ✓ Start with Windows (user `Run` registry key; checked only if it points to this `.exe` and isn't disabled in Task Manager; checking it clears that "Disabled". Not affected by "Restore defaults")
  - Language ▸ Automatic / Deutsch / English / Español / Français / Italiano / Português (native names in alphabetical order)
  - Restore defaults... (with confirmation): resets all options, the alert limits and the window size to their defaults, keeping the position
  - About...: box with name, version, author, license (MIT) and build date (`__DATE__`, as yyyy-mm-dd), in all 6 languages (user request, 2026-12-04)
  - Exit
- [x] Opacity via `WS_EX_LAYERED` + `SetLayeredWindowAttributes` (`WS_EX_LAYERED` is removed at 100 %)
- [x] Borderless: `WS_POPUP`; the edges (6 logical px) resize and the rest drags; double-click maximizes and restores (`WS_MAXIMIZEBOX`), limited to the work area (`WM_GETMINMAXINFO`) so it doesn't cover the taskbar
- [x] Right-click: since the client area answers `HTCAPTION`, the click arrives as `WM_NCRBUTTONUP` and is handled there; on the real title bar it still opens the system menu
- [x] Save the position and size on `WM_EXITSIZEMOVE` and on exit, not on every move
- [x] Validate the position at startup in case the monitor was disconnected. Since 2026-12-04 (`fit_to_monitor`): if less than half the width or height falls within the work area of the nearest monitor, the window is brought into it (shrinking if it doesn't fit). Before, `MonitorFromRect` accepted 1 visible px: the window opened invisible in a remote session with a single monitor. The same applies at runtime, on `WM_DISPLAYCHANGE`

- [x] Memory alert (worse of the two signals, with `MemHysteresis` = 5 points of hysteresis so it doesn't flicker):
  - commit / limit: warning ≥ `CommitWarn` (80 %), critical ≥ `CommitCrit` (90 %): risk of running out of memory
  - physical RAM in use: warning ≥ `RamWarn` (90 %), critical ≥ `RamCrit` (95 %): risk of slowdown from paging
  - Values outside 1–100 fall back to the default; warning > critical becomes critical. In a narrow window, the commit part is omitted

**Deliverable:** preferences persist between runs.

**Tested (Phase 3):** `.ini` created on close; options read from the `.ini` (style/topmost/layered checked via `GetWindowLongPtr`); physical right-click → menu → toggling "Borderless"; dragging saves X/Y; position outside every monitor → default; read-only folder → `%APPDATA%\resmonl\resmonl.ini`. `.exe` at 44 KB.

### Phase 4: Hardening and optimization (≈ 1.5 days)
- [ ] 24 h test: handles, GDI objects and working set stable
- [ ] Edge cases: no GPU or driver without counters (panel shows "n/a"), PDH unavailable, NIC added or removed, sleep and hibernation (drop the delta of the first sample after resuming, via `WM_POWERBROADCAST`)
- [ ] Hybrid GPU (iGPU + dGPU): define the aggregation as the maximum across adapters and document the choice
- [ ] Runtime DPI or monitor change
- [x] `ImmDisableIME(-1)` before creating the window (the app has no text field and doesn't handle the keyboard): stops loading the TSF chain (31 → 23 DLLs). Measured (average of 3 runs): working set −4.3 MB (12.4 → 8.1 MB without PDH; 21.6 → 17.8 MB with PDH) and private bytes −0.5 MB (2.0 → 1.5 MB without PDH). Cost: `-limm32`, a DLL that `user32` already loads
- [ ] `SetProcessWorkingSetSize(-1,-1)` after initialization (optional, assess the real effect)
- [ ] `SetCoalescableTimer` with a tolerance of about 10 % of the interval
- [ ] Measure and record all section 2 metrics in the `README`

**Deliverable:** release candidate within the targets.

### Phase 5: Release (≈ 0.5 day)
- [~] `README.md`: usage, settings, metrics and how to build (2026-12-03); screenshots still missing
- [ ] Versioning (`VERSIONINFO` in the `.rc`)
- [ ] Code signing (optional) and published SHA-256 hash
- [ ] Distribution: single portable `.exe` (+ `.zip`)

**Estimated total: ≈ 7 days of development.**

## 5. Proposed directory layout

```
resmonl/
├─ src/
│  ├─ main.c          # WinMain, message loop, WndProc
│  ├─ render.c/.h     # backbuffer, panels and GDI graphs
│  ├─ ring.c/.h       # static ring buffers
│  ├─ config.c/.h     # reading and writing the .ini and the context menu
│  ├─ lang.c/.h       # interface text (pt, en, es, de, fr, it), built in
│  └─ collect/
│     ├─ cpu.c  mem.c  net.c  disk.c  pdh.c  collect.c/.h
├─ res/
│  ├─ resmonl.rc  resmonl.ico  resmonl.manifest
├─ build.bat
├─ ROADMAP.md
└─ README.md
```

## 6. Risks and mitigation

| Risk | Impact | Mitigation |
|---|---|---|
| PDH: fixed cost of ≈ 9 MB and 1.6 to 2.9 s init (measured) | RAM and startup time | targets revised (§2); since Phase 2 the window opens first and `pdh_init` runs afterwards (the GPU shows "…" until it is ready) |
| Expensive `GPU Engine(*)` counter: hundreds of per-process instances | CPU | measured: ≈ 0.7 ms inside pdh; acceptable with the 2 ms target |
| Localized PDH counter names (pt-BR) | collector breaks | `PdhAddEnglishCounterW` |
| Disk without `IOCTL_DISK_PERFORMANCE` support, or a machine with only disks excluded by the filter | disk "n/a" | `resmonl-probe` lists each `PhysicalDrive` and says whether it counts. Only one internal NVMe was tested; the USB/VHD/Spaces exclusion is in the code but hasn't been exercised |
| Network double counting (VPN, vSwitch) | inflated values | filter on `HardwareInterface` by default |
| GPU driver without counters (VMs, RDP) | GPU "n/a" | degrade gracefully and hide the value |
| Flicker / painting cost at high DPI | CPU and UX | single backbuffer, paint only what is needed |

## 7. Definition of done (v1.0)

- The 5 graphs update at the configured interval and match Task Manager (±5 %).
- All section 2 targets were met and measured.
- Settings persist; the window reopens in the same place, with the same size and the same options.
- 24 h running with no handle, GDI or memory leaks.
- A single `.exe`, with no installer and no external dependencies.

## 8. Backlog (post-v1)

Items raised in the interview and deliberately left out:

- Minimize to tray (the icon already exists, decision 8: clicking it hides the window, but the minimize button still goes to the taskbar)
- Threshold alerts (color change or blinking) on the other resources; the memory one already exists (decision 6)
- Page file reads per second (hard faults/s, `\Memory\Pages Input/sec`): the direct signal of paging getting in the way. Cheap with PDH on (the catalog is already loaded); without PDH, via `NtQuerySystemInformation(SystemPerformanceInformation)` (semi-documented)
- CSV log with rotation
- Choose which disks and NICs count toward the total
- Per-core, per-disk, per-interface and per-GPU metrics
- Top N processes per resource
- Borderless overlay/HUD mode, pinned to a corner
- Light and dark themes following the system (`AppsUseLightTheme`)
- CRT-free build (`-nostdlib -nostartfiles`, custom `wWinMainCRTStartup`, no `api-ms-win-crt-*`). Estimated gain: 5 to 10 KB in the exe and RAM ≈ 0 (`gdi32full`, `combase` and `pdh` load `ucrtbase` anyway, checked on 2026-12-03); requires formatting floats by hand (`wsprintfW` doesn't format them). Moved out of Phase 4 on 2026-12-03: the exe was already 44 KB
- GPU without PDH (`D3DKMTQueryStatistics`, no header in MinGW) to save ≈ 9 MB and about 2 s of init. Disk already left PDH (`disk.c`)
- Temperatures (requires a driver or vendor WMI, which conflicts with lightness)
