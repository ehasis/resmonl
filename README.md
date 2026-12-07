<h1><img src="docs/icon.png" width="48" height="48" align="absmiddle" alt=""> Resource Monitor Lite (resmonl)</h1>

**A tiny Windows resource monitor: CPU, memory, disk, network and GPU graphs in a 66 KB `.exe`, using about 2 MB of RAM.**

<p align="center">
  <img src="docs/screenshot.png" width="300" align="top" alt="resmonl window with the CPU, memory, disk, network and GPU graphs">
  &nbsp;&nbsp;
  <img src="docs/screenshot-compact.png" width="300" align="top" alt="resmonl in compact mode: one card with the CPU, memory, disk, network and GPU lines over each other">
</p>
<p align="center"><sub>Normal mode (left) and compact mode (right)</sub></p>

An **ultra-light** resource monitor for Windows: a compact window with 5 live graphs (CPU, memory, disk, network and GPU) and a tray icon with CPU, memory and disk bars. Written in C using only Win32 + GDI, with no frameworks and no external DLLs: a single `.exe` of about 66 KB, with the user interface in Portuguese, English, Spanish, German, French and Italian built in.

## What it shows

| Panel | Value | Source |
|---|---|---|
| **CPU** | total usage % | `GetSystemTimes` |
| **Memory** | % in use · GB used / total · commit / commit limit | `GlobalMemoryStatusEx` |
| **Disk** | read + write rate · % active time (internal disks) | `IOCTL_DISK_PERFORMANCE` |
| **Network** | received (area) and sent (line) on physical interfaces | `GetIfTable2` |
| **GPU** | usage % (maximum across engines) · dedicated VRAM | PDH (off by default) |

The graphs keep the last 120 samples. All values are aggregate totals: there is no breakdown per core, per disk or per process.

### Memory alert

The memory panel gets a colored border when the machine gets close to its limit:

- **Yellow border (warning)** and **red border (critical)**. At critical, the part of the value that triggered the alert also turns red.
- Two signals are tracked, and the worse of the two wins:
  - **Commit / commit limit** (default: 80 % and 90 %). This is the risk of *running out* of memory: the limit is RAM plus the page file.
  - **Physical RAM in use** (default: 90 % and 95 %). This is the risk of *slowdown*, because Windows starts compressing memory and paging to disk.
- The alert only clears when the value drops 5 points below the line, so it doesn't flicker.

Having commit above physical RAM is normal: programs reserve more memory than they actually use. What matters is the distance to the limit.

### Tray icon

Three vertical bars, like the Task Manager's: **CPU** (turquoise), **memory** (RAM in use, blue) and **disk** (% active time, lime green). The memory bar turns **yellow** or **red** together with the memory alert.

- **Click:** hides the window or brings it back.
- **Right-click:** opens the same menu as the window.
- **Mouse over the icon:** shows the values as text (CPU, memory and commit, disk, network and, if enabled, GPU).
- On Windows 11, new icons are hidden under the "^" arrow. To keep it always visible, drag it onto the taskbar or turn it on in *Settings > Personalization > Taskbar > Other system tray icons*.
- The icon is only redrawn when a bar moves to another step (16 steps at 100 % DPI). It costs about 0.3 MB of private bytes and can be turned off from the menu.

### Lightness

Measured on Windows 11, with a 1 s interval:

| Metric | Without GPU (default) | With GPU (PDH) |
|---|---|---|
| Private bytes | ≈ 1.9 MB (≈ 1.6 MB without the tray icon) | ≈ 11 MB |
| Working set | ≈ 10.4 MB (≈ 9 MB without the tray icon) | ≈ 19 MB |
| CPU | ≈ 0.2 % of one core with the window visible; less when minimized | |

PDH, the Windows performance counter API, costs about 9 MB and 2 s at startup. That's why the GPU panel is off by default.

## Usage

1. Run `resmonl.exe`. There is no installer and no dependencies. Only one copy runs at a time: running it again brings the open window to the front, even when it is hidden in the tray.
2. To move the window, drag it from anywhere. In borderless mode, the edges resize it and a double-click maximizes it.
3. **Right-click** opens the menu, in groups (window, data, Windows integration, app):
   - **Always on top**
   - **Borderless**
   - **Compact mode:** a single card with one line per resource, drawn over each other, and the current values above it (CPU, memory, disk and GPU in %, disk as active time; network on its own automatic scale). Each mode remembers its own window height (150 px by default in compact mode)
   - **Opacity:** from 100 % down to 60 %
   - **Show:** turns each indicator on or off (CPU, Memory, Disk, Network, GPU). Hidden cards disappear and the others get taller; the window size does not change. The last visible indicator cannot be turned off. GPU uses Windows PDH and costs about 9 MB of memory, which is only released when the app restarts
   - **Interval:** 0.5 s, 1 s, 2 s or 5 s
   - **Tray icon:** turns the icon with the CPU, memory and disk bars on or off. Turning it off brings back a window that was hidden through the icon
   - **Start with Windows:** opens resmonl when you sign in to Windows (the user's `Run` registry key, no administrator needed). If the `.exe` moves to another folder, check it again
   - **Language:** automatic (follows the Windows language; English if it is not one of the supported ones), Portuguese, English, Spanish, German, French or Italian. The change takes effect immediately
   - **Restore defaults...:** resets the options (including the language), the alert limits and the window size to their defaults, keeping the position
   - **About...:** name, version, author, license and build date
   - **Exit**

### Settings (`resmonl.ini`)

The menu options and the window position and size are saved in `resmonl.ini`:

- If a `resmonl.ini` already exists in the `.exe` folder (even an empty one), it is used. This is **portable mode**: create an empty file with that name next to the `.exe` to turn it on.
- Otherwise, the app uses `%APPDATA%\resmonl\resmonl.ini`.

The memory alert limits can only be changed by editing the file. Edit it with resmonl closed, because it rewrites the `.ini` on exit.

| Key | Default | Description |
|---|---|---|
| `Interval` | `1000` | Time between samples, in ms: 500, 1000, 2000 or 5000 |
| `TopMost` | `0` | Always on top (0/1) |
| `Opacity` | `100` | Opacity, from 40 to 100 (%) |
| `Borderless` | `1` | Borderless window (0/1) |
| `Compact` | `0` | Compact mode: one card with overlapping lines (0/1) |
| `HCompact` | — | Window height in compact mode, in pixels (`H` is the height in normal mode) |
| `ShowCpu`, `ShowMemory`, `ShowDisk`, `ShowNetwork` | `1` | Show each indicator (0/1) |
| `ShowGpu` | `0` | Show the GPU panel, through PDH (0/1). Called `UsePdh` up to 1.0.0; the old name is still read and is replaced on the next save |
| `Tray` | `1` | Tray icon (0/1) |
| `Language` | `auto` | Interface language: `auto` (follows Windows), `pt`, `en`, `es`, `de`, `fr` or `it` |
| `CommitWarn` / `CommitCrit` | `80` / `90` | Commit alert, in % of the commit limit |
| `RamWarn` / `RamCrit` | `90` / `95` | Physical RAM in use alert, in % |
| `MemHysteresis` | `5` | How many points the value must drop for the alert to clear (0 to 20) |
| `X`, `Y`, `W`, `H` | — | Window position and size, in pixels |

Out-of-range values fall back to the default.

### Requirements

- Windows 10 1809 or later, or Windows 11, 64-bit.

## Building

### Required tools

| Tool | What for | Link |
|---|---|---|
| **LLVM-MinGW (UCRT variant)** | `clang` compiler, `lld` linker and `windres` (compiles the icon and the manifest) | <https://github.com/mstorsjo/llvm-mingw> |
| Git (optional) | Cloning the repository | <https://git-scm.com/download/win> |

You don't need Visual Studio or the Windows SDK: LLVM-MinGW already ships the Win32 headers and libraries.

### Installing LLVM-MinGW

**Option 1: winget (recommended)**

```powershell
winget install MartinStorsjo.LLVM-MinGW.UCRT
```

winget adds the package's `bin` folder to `PATH`. Then open a **new** terminal so the `PATH` is reloaded.

**Option 2: manual**

1. On the [releases](https://github.com/mstorsjo/llvm-mingw/releases) page, download `llvm-mingw-<version>-ucrt-x86_64.zip`.
2. Extract it, for example to `C:\llvm-mingw`.
3. Add `C:\llvm-mingw\bin` to the user `PATH` (Settings → System → About → Advanced system settings → Environment Variables).
4. Open a new terminal.

**To check the installation:**

```powershell
clang --version
windres --version
```

### Compiling

In the project folder, from Command Prompt or PowerShell:

```bat
build.bat            :: release (default): build\resmonl.exe, optimized for size
build.bat debug      :: debug: build\resmonl.exe without optimization + build\resmonl.pdb
build.bat probe      :: console tool: build\resmonl-probe.exe
```

From PowerShell, outside the project folder, use the full path, for example `cmd /c C:\path\resmonl\build.bat`.

`resmonl-probe.exe` is a diagnostic tool. It prints the samples to the console, the cost of each collector in microseconds and the memory used. It also lists the physical disks and says which ones count toward the total:

```bat
build\resmonl-probe.exe [samples] [interval_ms] [nopdh]
```

### Checking the result

The `.exe` should depend only on system DLLs and the UCRT (`api-ms-win-crt-*`, which is part of Windows 10 and 11):

```powershell
llvm-objdump -p build\resmonl.exe | Select-String "DLL Name"
```

## Code layout

```
build.bat            build script (release, debug, probe)
res/                 icon, manifest (per-monitor v2 DPI) and .rc
docs/                README images (icon and screenshots)
src/main.c           window, menu, timer and applied settings
src/render.c         panel drawing with GDI (backbuffer, no per-frame allocation)
src/config.c         reading and writing resmonl.ini
src/autostart.c      start with Windows (user Run registry key)
src/tray.c           tray icon (CPU, memory and disk bars)
src/lang.c           interface text in 6 languages (built in)
src/ring.h           ring buffers for the series (static memory)
src/collect/         collectors: cpu, mem, disk, net and pdh (GPU)
src/probe.c          resmonl-probe console tool
ROADMAP.md           scope, decisions, lightness targets and phases
```

## License

[MIT](LICENSE) © 2026 Edison Henrique Andreassy
