<div align="center">

# Camera FPS Meter

**See how many frames your camera *really* delivers – live, inside OBS Studio 33+.**

[![License: GPL-2.0-or-later](https://img.shields.io/badge/license-GPL--2.0--or--later-blue.svg)](LICENSE)
![OBS Studio 33+](https://img.shields.io/badge/OBS%20Studio-33%2B-302E31)
![Linux](https://img.shields.io/badge/Linux-tested-2ea44f)
![Windows](https://img.shields.io/badge/Windows%2010%2F11-untested%20beta-yellow)
[![Release 0.1.3-beta1](https://img.shields.io/badge/release-0.1.3--beta1-orange)](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.3-beta1)

**English** · [Deutsch](README.de.md)

[Download & Install](#install) · [Dock Tour](#what-you-see-in-the-dock) · [Why Low Light Drops FPS](#exposure-the-usual-suspect) · [3-Step OBS Setup](#first-steps-in-obs) · [Troubleshooting](#troubleshooting) · [How It Works](#how-it-works) · [Build](#build-from-source)

<br>

**No Python or extra tools** · **Never alters your video (~10 µs/frame)** · **Says `"?"` instead of guessing**

<table>
<tr>
<td align="center"><img src="docs/images/dock-ok-en.png" width="305" alt="Dock showing a smooth 60 FPS camera"><br><sub><b>Smooth:</b> 60 delivered · 60 new frames/s</sub></td>
<td align="center"><img src="docs/images/dock-drop-en.png" width="305" alt="Dock showing a drop to 40 FPS with a persistent drop alert"><br><sub><b>Drop caught:</b> OBS still outputs 60, the camera dropped to 40</sub></td>
</tr>
</table>

<sub>Real dock widget rendered with frame-by-frame recordings from a 1080p60 USB webcam.</sub>

</div>

---

## Why this exists

Your OBS status bar says **60 FPS**. Your facecam still looks choppy. What happened?

Many webcams quietly drop to **40 or 30 frames per second** as soon as the room gets dim: the exposure time grows longer than one frame tick, so the camera simply skips pictures. OBS keeps showing its own *canvas output* rate (60), and nothing warns you that the camera feeds it fewer frames. Capture cards and mirrorless cameras often do the opposite: they **repeat** the previous picture to pad a 30 fps camera out to a 60 fps HDMI signal.

**Camera FPS Meter** inspects every arriving frame and separates the two numbers that matter:

<div align="center">
<img src="docs/images/delivered-vs-new.svg" width="720" alt="Three examples: a healthy camera (60/60), a source that repeats frames (60/30), a camera that drops frames (40/40)">
</div>

- **Delivered** – how many frames per second arrive from the camera or capture card.
- **New** – how many of those frames actually contain a *new* picture (duplicates are detected and not counted).

---

## What you see in the dock

<table>
<tr>
<td width="365"><img src="docs/images/dock-automation-en.png" width="355" alt="The Camera FPS Meter dock with numbered callouts 1 to 8"></td>
<td valign="top">

1. **Traffic light & status** – green (≥ 95 % of target), yellow (≥ 75 %), red below. A 1-second hold time prevents flicker on border values.
2. **Big number** – truly *new* frames per second. If duplicates and new frames cannot be separated cleanly (e.g. a completely still scene), it shows **`?`** and a range instead of inventing a number.
3. **Target / Delivered / New** – side by side. Target defaults to your OBS video output rate.
4. **Frame strip** – the last second, one bar per target tick: tall = new frame, short = repeat, outline = missing frame (gap).
5. **30-second history** – live curve against your target (dashed line).
6. **Cause hint** – phrased honestly as a *guess* unless measured camera exposure proves the cause.
7. **Camera automation** – read-only check showing whether focus, exposure and white balance are on `Manual` or `Automatic` (Linux: V4L2; Windows: DirectShow – see [Limitations](#limitations--help-wanted)).
8. **Controls** – override target FPS, adopt the current reading in one click, **turn measurement completely off**, or record diagnostic CSVs.

</td>
</tr>
</table>

The dock adapts automatically to dark and light OBS themes:

<div align="center"><img src="docs/images/dock-ok-light-en.png" width="250" alt="The dock in a light OBS theme"></div>

### Persistent drop alerts

If your camera drops from "smooth" to "below target" mid-stream, the dock border lights up and a timestamped banner stays visible until you dismiss it – so you still catch temporary drops after looking back at OBS.

### Exposure: the usual suspect

<div align="center">
<img src="docs/images/exposure-budget.svg" width="720" alt="Timeline chart comparing 14.9 ms, 23.8 ms and 33.3 ms exposure times against the 16.7 ms frame budget at 60 FPS">
</div>

A camera cannot finish a frame faster than its exposure time. At 60 FPS, each tick is **1000 ÷ 60 = 16.7 ms**. Whenever manual exposure – or auto-exposure in a dim room – exceeds 16.7 ms, the camera misses ticks and drops to ~40 or 30 FPS.

On **Linux (V4L2)** the plugin reads the exposure setting (read-only) and checks whether it fits into one target frame:

| What the plugin detects | What the dock tells you |
|---|---|
| Manual exposure **longer** than one frame tick | *"Exposure time too long: 23.8 ms, at most 16.7 ms allowed"* |
| Manual exposure fits, yet FPS is still low | *"Exposure time is not the cause"* → check USB bandwidth, hub, format, camera DSP |
| Exposure on **Automatic** while FPS is low | Guess: auto-exposure lengthens shutter time in low light → switch exposure to manual |
| Not readable (capture cards, PipeWire, macOS …) | General exposure/light guess based on the measured frame gap |

On **Windows (DirectShow)** the plugin reads whether focus, exposure and white balance are on `Automatic` or `Manual`. It intentionally omits the millisecond value because DirectShow reports exposure only in coarse power-of-two steps (`log2` seconds), which could falsely judge a 20 ms exposure as "fits 16.7 ms".

**Real measurement on a 1080p60 USB webcam** (focus, exposure mode and white balance all set to manual; only exposure time changed):

| Manual exposure setting | Truly new frames / s | Dock verdict |
|---|---|---|
| `23.8 ms` | **42** | Red – *"about 24 ms"* (predicted before checking `v4l2-ctl`) |
| `14.9 ms` | **59.4** (58 s average) | Green – smooth |

---

## Install

All ready-made packages are attached to **[Release `0.1.3-beta1`](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.3-beta1)**.

| Your system | Download file | Install | Status |
|---|---|---|---|
| **[1. Windows 10 / 11 (64-bit)](#1-windows-10--11)** | `camera-fps-meter-0.1.3-windows-x64.zip` | Extract ZIP → double-click `install.bat` | ⚠️ Untested beta |
| **[2. Ubuntu / Pop!_OS / Debian / Mint](#2-ubuntu--pop_os--debian--linux-mint)** | `camera-fps-meter-0.1.3-linux-x86_64.tar.xz` *(or `.deb`)* | `./install.sh` *(no root)* or `sudo apt install ./*.deb` | ✅ Tested (OBS 33.0.2) |
| **[3. Arch Linux / CachyOS / Manjaro](#3-arch-linux--cachyos--manjaro--endeavouros)** | `camera-fps-meter-0.1.3-linux-x86_64.tar.xz` *(or `PKGBUILD`)* | `./install.sh` *(no root)* or `makepkg -si` | ⚠️ Paths verified, live test open |

> [!IMPORTANT]
> **Requires OBS Studio 33 or newer (64-bit).** OBS 32 and older use a different plugin loader path and are not supported. **No Python, FFmpeg or extra background tools are needed** – every archive is self-contained and includes an offline guide (`ANLEITUNG-WINDOWS.txt` / `ANLEITUNG-LINUX.txt`, English & German).

---

### 1. Windows 10 / 11

> [!WARNING]
> **Untested beta.** The Windows binary compiles with zero warnings under MSVC and passes all 53 core tests in CI, but has not been run inside OBS on Windows yet (including the new DirectShow camera-automation readout). Please [open an issue](https://github.com/Avacon00/camera-fps-meter/issues) and tell us how it behaves on your PC!

**Fresh Windows checklist:**
- **OBS Studio 33+** (64-bit) from [obsproject.com](https://obsproject.com/download).
- **Microsoft Visual C++ 2015–2022 Redistributable (x64):** if you installed OBS with the normal OBS installer, **you already have it**. Only if you run OBS from a portable ZIP on a brand-new Windows install, install [`vc_redist.x64.exe` from Microsoft](https://aka.ms/vs/17/release/vc_redist.x64.exe) once (`install.bat` checks for it automatically and offers the link if missing).

**Recommended install (`install.bat`):**
1. Close OBS Studio.
2. Download `camera-fps-meter-0.1.3-windows-x64.zip` from the [release page](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.3-beta1).
3. **Right-click the ZIP → Extract All… → Extract** *(do not run `install.bat` directly inside Windows Explorer's unextracted ZIP preview)*.
4. Open the extracted folder and double-click **`install.bat`**. Confirm the Windows administrator prompt with **Yes** – the script verifies that OBS is closed, checks the Visual C++ runtime, and installs to `C:\ProgramData\obs-studio\plugins\camera-fps-meter\`.
5. Start OBS and follow **[First steps in OBS](#first-steps-in-obs)**.
6. **Uninstall:** close OBS and double-click `uninstall.bat`.

<details>
<summary><b>Manual install (without script) &amp; Portable OBS</b></summary>

1. Close OBS Studio.
2. Paste `C:\ProgramData\obs-studio\plugins` into the Windows Explorer address bar and press Enter (`C:\ProgramData` is hidden by default; create `obs-studio\plugins` if needed).
3. Copy the `camera-fps-meter` folder from the ZIP into it so this file exists:
   ```text
   C:\ProgramData\obs-studio\plugins\camera-fps-meter\bin\64bit\camera-fps-meter.dll
   ```
4. **Portable OBS (`--portable` / `portable_mode.txt`):** portable OBS does not scan `C:\ProgramData`. Copy `camera-fps-meter\bin\64bit\camera-fps-meter.dll` to `<OBS-folder>\obs-plugins\64bit\` and the contents of `camera-fps-meter\data\` to `<OBS-folder>\data\obs-plugins\camera-fps-meter\`.

</details>

---

### 2. Ubuntu / Pop!_OS / Debian / Linux Mint

**Fresh system checklist:**
- **OBS Studio 33+** installed as a **native distro/PPA package** (`ppa:obsproject/obs-studio`), x86_64, Qt ≥ 6.4, glibc ≥ 2.34.
- **Do NOT use Flatpak OBS** from Pop!_Shop / Software Center: Flatpak runs OBS inside a sandbox that ignores standard plugin paths (`install.sh` detects Flatpak automatically and warns you). No extra runtimes needed – `obs-studio` already pulls in Qt 6.

**Option A – Recommended (per-user install, no `sudo` needed):**
```sh
tar xJf camera-fps-meter-0.1.3-linux-x86_64.tar.xz
cd camera-fps-meter-0.1.3-linux-x86_64
./install.sh          # checks Flatpak, OBS >= 33 & shared libraries; installs to ~/.local/share/obs-studio/plugins/camera-fps-meter
```
Restart OBS, then continue with **[First steps in OBS](#first-steps-in-obs)**. Remove anytime via `./uninstall.sh`.

**Option B – System-wide `.deb` package (Ubuntu 26.04, Pop!_OS 26.04, Debian 13+):**
```sh
sudo apt install ./camera-fps-meter-0.1.3-x86_64-linux-gnu.deb
```

---

### 3. Arch Linux / CachyOS / Manjaro / EndeavourOS

> [!NOTE]
> Install paths (`/usr/lib/obs-modules/plugins`) and binary compatibility are verified, but nobody has reported a live Arch / CachyOS run yet – [feedback welcome](https://github.com/Avacon00/camera-fps-meter/issues)!

**Fresh Arch / CachyOS checklist:**
- Install native **OBS Studio 33+** via `pacman` (**not Flatpak**):
  ```sh
  sudo pacman -S obs-studio
  ```
  This automatically pulls in `qt6-base` and all required libraries.

**Option A – Quick per-user install from `.tar.xz` (no `sudo`):**
```sh
tar xJf camera-fps-meter-0.1.3-linux-x86_64.tar.xz
cd camera-fps-meter-0.1.3-linux-x86_64
./install.sh
```

**Option B – Native `pacman` package via [`packaging/arch/PKGBUILD`](packaging/arch/PKGBUILD):**
```sh
sudo pacman -S --needed base-devel git cmake ninja simde obs-studio qt6-base
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter/packaging/arch
makepkg -si           # runs all 53 tests and installs via pacman (remove with: sudo pacman -R camera-fps-meter)
```

---

## First steps in OBS

<div align="center">
<img src="docs/images/first-steps.svg" width="720" alt="Three-step visual guide: 1. Run installer, 2. Add Camera FPS Meter under top Audio/Video Filters (not Effect Filters), 3. Open Docks menu">
</div>

1. **Add the filter to your camera:** Right-click your camera / video capture source → **Filters** → in the **top** list (**Audio/Video Filters**, *not* the bottom Effect Filters list!) click **`+`** → **Camera FPS Meter**.
2. **Open the dock:** In OBS's top menu bar click **Docks** → **Camera FPS Meter** and drag it wherever you like in your layout.
3. **Lock your target rate:** Turn on your normal stream lighting and click **Use current value as target** once (useful if your camera intentionally runs at 30 or 50 FPS inside a 60 FPS OBS canvas).

> [!TIP]
> Make sure your OBS video output rate (*Settings → Video → Common FPS Values*) is **at least as high** as your camera's frame rate (e.g. OBS at 60 FPS for a 60 FPS camera), because OBS delivers at most one async frame per output tick to filters.

---

## Troubleshooting

| Symptom | Cause & quick fix |
|---|---|
| *"Camera FPS Meter" is missing when I click `+` in Filters* | Click **`+`** in the **top** box (**Audio/Video Filters**), not the bottom *Effect Filters* box. Also make sure the source is an async camera / video capture device (not Game Capture or Display Capture). |
| *Neither the filter nor the dock entry shows up after restarting OBS* | 1) Check **Help → About**: you need **OBS Studio 33+**. 2) On Linux, make sure you launched the native `obs` package, **not Flatpak OBS**. 3) On Windows, if you use `portable_mode`, see the *Portable OBS* note under Windows install. |
| *`install.bat` says plugin files were not found* | You double-clicked `install.bat` inside Windows Explorer's unextracted ZIP preview. Right-click the `.zip` → **Extract All…** first, then run `install.bat` from the extracted folder. |
| *Fresh Windows + portable OBS: plugin still fails to load* | Install Microsoft's official [`vc_redist.x64.exe`](https://aka.ms/vs/17/release/vc_redist.x64.exe) (Visual C++ 2015–2022 Redistributable x64) and restart OBS. |
| *The big number shows `?` ("unsure") instead of FPS* | The image is almost completely motionless (e.g. lens cap on or static frame), so noise and repeated frames look identical. Wave your hand in front of the camera – the live FPS appears within a second. |

Still stuck? Open **Help → Log Files → View Current Log** in OBS, search for `camera-fps-meter`, and attach those lines (plus a CSV recording if the dock loads) to a [GitHub Issue](https://github.com/Avacon00/camera-fps-meter/issues).

---

## How it works

<div align="center">
<img src="docs/images/how-it-works.svg" width="720" alt="Pipeline: camera, OBS source, Camera FPS Meter filter, measuring core, dock / CSV / log">
</div>

- **Non-invasive filter:** compares a tiny **96 × 54 brightness grid** of each frame against the previous frame and returns the video frame untouched.
- **Adaptive duplicate threshold:** noise differs wildly across MJPEG webcams and capture cards, so the threshold is learned live from the incoming stream instead of hardcoded. If repeats and new frames overlap, the plugin reports **unsure** rather than guessing.
- **Arrival-time clock:** uses monotonic arrival timestamps inside OBS because hardware/driver timestamps are missing or erratic on several camera stacks (e.g. PipeWire).
- **Negligible CPU load:** roughly **10 µs per 1080p frame** (~0.06 % of one CPU core at 60 FPS). Camera-control polling runs in a background thread every 15 seconds and stops completely when you click *Turn measurement off*.

### Verified accuracy (`tools/gegenprobe.py`)

An automated counter-test feeds 6 synthetic MJPEG videos with **known ground truth** into an isolated OBS 33.0.2 instance and checks the plugin's output:

| Test video (delivered / truly new) | Plugin reading | Result |
|---|---|---|
| `60 / 60` | `60.0 / 60.0` | ✅ |
| `60 / 30` (30 fps duplicated into 60) | `60.0 / 30.0` | ✅ |
| `60 / 24` (3:2 pulldown into 60) | `60.0 / 24.0` | ✅ |
| `60 / 30` + fresh sensor noise on every repeat | `60.0 / 30.0` (*separated*) | ✅ |
| `40 / 40` | `40.0 / 40.0` | ✅ |
| `60 / 60` nearly motionless gradient + noise | *"unsure"*, range `0–60` (contains truth) | ✅ honest |

---

## FAQ

**Does it alter my video or add latency?** No. It reads 5,184 luminance bytes in ~10 µs and hands the original frame pointer straight back to OBS. Clicking *Turn measurement off* bypasses all processing completely.

**Is the dock visible to my viewers?** No. It is an OBS dock for you alone – nothing is drawn onto your stream canvas.

**Does it follow OBS's language?** Yes. English (`en-US`) and German (`de-DE`) are built in and selected automatically from your OBS UI language.

**Does anything phone home?** No network access, no telemetry. Diagnostic CSVs are written locally only while you click *Start recording* (Linux: `~/.config/obs-studio/plugin_config/camera-fps-meter/recordings/`, Windows: `%APPDATA%\obs-studio\plugin_config\camera-fps-meter\recordings\`).

---

## Build from source

You only need this if you want to modify the code or package for another distribution.

<details>
<summary><b>Build on Linux (Ubuntu / Debian / Fedora / Arch)</b> – click to expand</summary>

Needs CMake ≥ 3.28, Ninja, a C++17 compiler, Qt 6 (`Widgets`), SIMDe, and OBS development headers (`libobs`, `obs-frontend-api`).

**1. Install build dependencies (Ubuntu 24.04+ / Debian-based):**
```sh
sudo apt install build-essential cmake ninja-build git pkg-config \
                 qt6-base-dev libgl1-mesa-dev libsimde-dev libobs-dev
```
*(If `obs-studio` is installed from `ppa:obsproject/obs-studio`, it already ships the headers – omit `libobs-dev`. Fedora: `gcc-c++ cmake ninja-build qt6-qtbase-devel simde-devel obs-studio-devel`; Arch: see [`packaging/arch/PKGBUILD`](packaging/arch/PKGBUILD).)*

**2. Configure, build, run all 53 tests & install for your user:**
```sh
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset ubuntu-x86_64
cmake --build build_x86_64
ctest --test-dir build_x86_64 --output-on-failure
tools/install-user.sh
```
`tools/package-linux-user.sh` builds the same `.tar.xz` archive attached to releases.

</details>

<details>
<summary><b>Build on Windows 10 / 11 (Visual Studio 2022 + CMake)</b> – click to expand</summary>

Needs (all free):
- **[Visual Studio 2022 Community](https://visualstudio.microsoft.com/vs/community/)** with workload **Desktop development with C++** and individual component **Windows 11 SDK (10.0.22621.0)** (required on Windows 10 too).
- **[CMake ≥ 3.28](https://cmake.org/download/)** (*Add CMake to the PATH* enabled) and **[Git for Windows](https://git-scm.com/download/win)**.

You do **not** need to pre-install OBS or Qt: the first `cmake --preset windows-x64` automatically fetches OBS 33.0.2 and pre-built `obs-deps` / Qt 6 (pinned by SHA-256 in `buildspec.json`) into `.deps/`.

```powershell
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset windows-x64
cmake --build --preset windows-x64
ctest --test-dir build_x64 -C RelWithDebInfo --output-on-failure
```

To install into `C:\ProgramData\obs-studio\plugins\camera-fps-meter\` (run PowerShell *as Administrator*, with OBS closed):
```powershell
cmake --install build_x64 --config RelWithDebInfo
```

</details>

---

## Limitations & help wanted

- **Tested on real hardware so far:** Linux (Pop!_OS 26.04, OBS 33.0.2) with a V4L2 USB webcam (MJPEG 1080p60) plus the 6-source automated counter-test.
- **Built & unit-tested in CI, awaiting real-world hardware reports:** Windows 10/11 in OBS 33, DirectShow camera-automation readout on real Windows webcams, live Arch / CachyOS installs.
- **Not tested yet:** HDMI capture cards (Elgato, AVerMedia …), mirrorless/DSLR cameras over HDMI or USB, H.264/HEVC camera streams, PipeWire camera sources, GPU-only sources, macOS.

**Want to help?** Try the plugin with your webcam, capture card or Windows setup and [open an issue](https://github.com/Avacon00/camera-fps-meter/issues) with a dock screenshot (and a short CSV recording if something looks off) – real hardware reports are the single biggest help toward `1.0`!

## License

GPL-2.0-or-later, see [LICENSE](LICENSE). Built from the [OBS plugin template](https://github.com/obsproject/obs-plugintemplate); unit tests use [doctest](https://github.com/doctest/doctest) (`MIT`, `tests/third_party`).
