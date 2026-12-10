<div align="center">

# Camera FPS Meter

**See how many frames your camera *really* delivers – live, inside OBS.**

[![License: GPL-2.0-or-later](https://img.shields.io/badge/license-GPL--2.0--or--later-blue.svg)](LICENSE)
![OBS Studio 33](https://img.shields.io/badge/OBS%20Studio-33-302E31)
![Linux](https://img.shields.io/badge/Linux-tested-2ea44f)
![Windows](https://img.shields.io/badge/Windows%2010%2F11-untested%20beta-yellow)
![Status](https://img.shields.io/badge/status-beta%200.1.2--beta1-orange)

**English** · [Deutsch](README.de.md)

<table>
<tr>
<td align="center"><img src="docs/images/dock-ok-en.png" width="300" alt="Dock showing a smooth 60 FPS camera"><br><sub>Smooth: 60 new frames per second</sub></td>
<td align="center"><img src="docs/images/dock-drop-en.png" width="300" alt="Dock showing a drop to 41 FPS with an alert"><br><sub>Drop: OBS says 60, the camera delivers 41</sub></td>
</tr>
</table>

<sub>Both screenshots are the real dock, rendered with recordings from a 1080p60 USB webcam.</sub>

</div>

## Why this exists

Your OBS says **60 FPS**. Your stream still looks choppy. What happened?

Many cameras quietly drop to **40 or even 30 frames per second** when the light gets dim – the exposure time grows longer than one frame, so the camera simply skips pictures. OBS keeps showing the *output* rate (60), and nothing tells you that the camera feeds it fewer pictures. Other sources do the opposite: they **repeat** the last picture to fill the rate, so "60 FPS" can hide only 30 real ones.

**Camera FPS Meter** looks at every frame that arrives and tells you the truth:

<div align="center">
<img src="docs/images/delivered-vs-new.svg" width="720" alt="Three examples: a healthy camera, a source that repeats frames, a camera that drops frames">
</div>

- **Delivered** – how many frames per second arrive from the source.
- **New** – how many of them contain a *new* picture. Repeated frames are recognized and not counted.

## What you see in the dock

<table>
<tr>
<td width="330"><img src="docs/images/dock-automation-en.png" width="320" alt="The Camera FPS Meter dock"></td>
<td valign="top">

1. **Traffic light and status** – green (≥ 95 % of your target), yellow (≥ 75 %), red below. A short hold time stops flickering at the borders.
2. **Big number** – new frames per second. If the plugin cannot tell repeats from new frames reliably (e.g. a perfectly still picture), it shows a **range or a "?"** instead of guessing.
3. **Target / Delivered / New** – the target defaults to the OBS output rate. Pick another one or press *Use current value as target*.
4. **Frame strip** – the last second, one bar per tick: tall = new, short = repeat, outline = gap.
5. **History** – the last 30 seconds, the target as a dashed line.
6. **Hint** – phrased as a *guess*, never as a fact. It also tells you when everything is fine.
7. **Camera automation** – whether focus, exposure and white balance are manual or automatic (Linux: V4L2 cameras; Windows: DirectShow cameras, see [Limitations](#limitations)).
8. **Controls** – target rate, take over the measured value, **turn the measurement off completely**, start a CSV recording.

</td>
</tr>
</table>

The dock follows the OBS theme – dark and light:

<div align="center"><img src="docs/images/dock-ok-light-en.png" width="240" alt="The dock in a light theme"></div>

### Drop alerts

When the rate falls from "fine" to "below target", the whole dock frame changes color and a message with the time stays until you dismiss it – so you notice even if you were not looking.

### Exposure: the usual suspect

A camera cannot expose a frame longer than the time between two frames. At 60 FPS that is **1000 ÷ 60 = 16.7 ms**. If the exposure time (manual, or chosen by the camera's automatic mode in low light) is longer, the camera drops to 40 FPS or less.

On Linux with V4L2 cameras the plugin reads the exposure time (read-only) and compares it with your target:

| What the plugin finds | What it tells you |
|---|---|
| Manual exposure **longer** than one frame | "Exposure time too long: 23.8 ms, at most 16.7 ms allowed" |
| Manual exposure fits, but the rate is low | "Exposure time is not the cause" – look at image processing, USB, the target |
| Exposure on **automatic** and the rate is low | A guess: the camera lengthens the exposure itself in the dark – set it to manual |
| Cannot be read (macOS, PipeWire, capture cards …) | The general guess "exposure too long" |

On Windows the plugin reads only whether focus, exposure and white balance are on automatic or manual. It does not show the exposure time in milliseconds: DirectShow reports it only in steps of powers of two, which is too coarse to say whether it fits your target. You still get the "exposure is on automatic" hint.

### A real example

Measured with a 1080p60 USB webcam. Focus, exposure mode and white balance were on manual; only the exposure time was changed:

| Exposure time | New frames per second |
|---|---|
| 23.8 ms | **42** |
| 14.9 ms | **59.4** (average over 58 s) |

The plugin's own hint said "about 24 ms" – before we looked at the setting.

## Install

Ready-made files are attached to the [0.1.2-beta1 release](https://github.com/Avacon00/camera-fps-meter/releases/tag/0.1.2-beta1). You need **OBS Studio 33 or newer** (64-bit; OBS 32 and older are not supported).

> **No Python, FFmpeg or background scripts required.** The plugin is a single self-contained native binary. Pick your system below – each download package also includes a plain-text offline guide (`ANLEITUNG-WINDOWS.txt` / `ANLEITUNG-LINUX.txt`, German & English, from the next release onward).

### 1. Windows 10 / 11

> ⚠️ **Untested beta.** The Windows build compiles and passes all automatic tests in CI, but nobody has run it in OBS yet. The reading of the camera automation (focus, exposure, white balance) has never run against a real camera. Please [tell us](https://github.com/Avacon00/camera-fps-meter/issues) whether it works for you.

**What you need (even on a brand-new Windows install):**
- **Windows 10 or 11 (64-bit)** and **OBS Studio 33+** (64-bit).
- **Microsoft Visual C++ 2015–2022 Redistributable (x64):** if you installed OBS with the standard OBS installer, **you already have this**. Only if you are on a fresh Windows install *and* run OBS from a portable ZIP, install [`vc_redist.x64.exe` directly from Microsoft](https://aka.ms/vs/17/release/vc_redist.x64.exe) once (`install.bat` checks this automatically for you).

**Step-by-step install:**
1. Close OBS Studio.
2. Download `camera-fps-meter-0.1.2-windows-x64.zip` from the release.
3. **Extract the entire ZIP first:** right-click the ZIP in Windows Explorer → **Extract All…** → **Extract** *(do not start scripts directly inside Explorer's unextracted ZIP preview)*.
4. **With `install.bat` (included from 0.1.3 onward):** open the extracted folder and double-click **`install.bat`**. Click *Yes* when Windows asks for administrator rights – it checks that OBS is closed and that the Visual C++ runtime is present, then copies the plugin to `C:\ProgramData\obs-studio\plugins\camera-fps-meter\`.
   **Manual install (also for `0.1.2-beta1`):** paste `C:\ProgramData\obs-studio\plugins` into the Explorer address bar (`C:\ProgramData` is hidden by default) and copy the `camera-fps-meter` folder into it so this file exists:
   ```
   C:\ProgramData\obs-studio\plugins\camera-fps-meter\bin\64bit\camera-fps-meter.dll
   ```
5. Start OBS, then continue with [First steps](#first-steps).

**Uninstall:** close OBS and double-click `uninstall.bat` (or delete `C:\ProgramData\obs-studio\plugins\camera-fps-meter`).

On Windows the dock shows focus, exposure and white balance (automatic or manual) of DirectShow cameras. This readout is new and has never run against a real camera; the exposure time in ms is Linux-only. Everything else works the same.

### 2. Ubuntu / Pop!_OS / Debian / Linux Mint

**What you need:**
- **OBS Studio 33+** as a **native system package** (`apt` / official PPA `ppa:obsproject/obs-studio`) on x86_64, Qt ≥ 6.4, glibc ≥ 2.34.
- **Do NOT use Flatpak OBS** from the Software Center / Pop!_Shop: Flatpak runs OBS inside a sandbox that ignores normal plugins. Nothing else (no Python, no extra runtimes) is needed – the native `obs-studio` package already pulls in Qt 6.

**Option A – Recommended (for your user account, no root/`sudo` needed):**
1. Download `camera-fps-meter-0.1.2-linux-x86_64.tar.xz` from the release.
2. Unpack it and run the installer (checks for Flatpak, OBS version and shared libraries automatically):
   ```sh
   tar xJf camera-fps-meter-0.1.2-linux-x86_64.tar.xz
   cd camera-fps-meter-0.1.2-linux-x86_64
   ./install.sh
   ```
   This copies the plugin to `~/.local/share/obs-studio/plugins/camera-fps-meter/`.
3. Restart OBS, then continue with [First steps](#first-steps).
4. **Uninstall:** `./uninstall.sh` or `rm -rf ~/.local/share/obs-studio/plugins/camera-fps-meter`

> The old location `~/.config/obs-studio/plugins/<name>/bin/64bit` is marked *legacy* in OBS 33 and will stop working in a later version. Use the path above.

**Option B – System-wide `.deb` package:**
```sh
sudo apt install ./camera-fps-meter-*-x86_64-linux-gnu.deb
```
*(Note: in `0.1.2-beta1` the `.deb` asks for Ubuntu 24.04's `t64` Qt package names and fails on Ubuntu/Pop!_OS 26.04 – use Option A there until `0.1.3`, where this is already fixed on `main`.)*

### 3. Arch Linux / CachyOS / Manjaro / EndeavourOS

> ⚠️ **Untested on a live Arch / CachyOS install** – the install paths and binary compatibility are verified, please [let us know](https://github.com/Avacon00/camera-fps-meter/issues) how it runs on your setup.

**What you need (even on a fresh Arch / CachyOS install):**
- Native **OBS Studio 33+** via `pacman` (**not Flatpak**):
  ```sh
  sudo pacman -S obs-studio
  ```
  This automatically installs `qt6-base` and all required libraries – no extra runtimes needed.

**Option A – Quick per-user install from the pre-built `.tar.xz` (no `sudo` needed):**
```sh
tar xJf camera-fps-meter-0.1.2-linux-x86_64.tar.xz
cd camera-fps-meter-0.1.2-linux-x86_64
./install.sh
```
Installs to `~/.local/share/obs-studio/plugins/camera-fps-meter/` and checks all shared libraries via `ldd`.

**Option B – Native `pacman` package via `PKGBUILD` ([packaging/arch/PKGBUILD](packaging/arch/PKGBUILD)):**
```sh
sudo pacman -S --needed base-devel git cmake ninja simde obs-studio qt6-base
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter/packaging/arch
makepkg -si
```
Builds the plugin, runs all 53 automatic tests and installs cleanly via `pacman` to `/usr/lib/obs-modules/plugins/` (remove anytime with `sudo pacman -R camera-fps-meter`).

### First steps

1. Right-click your camera source → **Filters** → **Audio/Video Filters** → **+** → **Camera FPS Meter**.
2. Open the dock from the **Docks** menu → *Camera FPS Meter*.

**The filter or the dock does not appear?** Look in **Help → Log Files → View Current Log** for lines with `camera-fps-meter`. They tell you whether OBS found and loaded the plugin – please include them in a bug report.

## Build

You only need this if you want to change the code or if the ready-made file does not run on your system.

### Linux

Tested on Ubuntu 24.04. Needs CMake ≥ 3.28, Ninja, a C++17 compiler, Qt 6 (Widgets), SIMDe and the OBS development files (`libobs`, `obs-frontend-api`).

**1. Install the build dependencies** (Ubuntu 24.04 / Debian-based):

```sh
sudo apt install build-essential cmake ninja-build git pkg-config \
                 qt6-base-dev libgl1-mesa-dev libsimde-dev libobs-dev
```

- If you installed OBS from the official PPA (`ppa:obsproject/obs-studio`), its `obs-studio` package already contains the development files – leave out `libobs-dev`.
- A plugin built against older OBS headers (e.g. OBS 30 from the Ubuntu archive) also runs in newer OBS versions. The other way round does not work.
- Other distributions (not tested, package names may differ): Fedora `gcc-c++ cmake ninja-build qt6-qtbase-devel simde-devel obs-studio-devel`, Arch `base-devel cmake ninja qt6-base simde obs-studio`.

**2. Build, test and install:**

```sh
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset ubuntu-x86_64
cmake --build build_x86_64
ctest --test-dir build_x86_64        # automatic tests
tools/install-user.sh                # copies to ~/.local/share/obs-studio/plugins/camera-fps-meter
```

`tools/package-linux-user.sh` packs the build into the same `.tar.xz` as on the release page.

### Windows 10/11

Needs (all free):

| Tool | Notes |
|---|---|
| [Visual Studio 2022](https://visualstudio.microsoft.com/vs/community/) (Community is enough) | In the installer pick the workload **Desktop development with C++** and, under *Individual components*, **Windows 11 SDK (10.0.22621.0)** – this SDK is required, also on Windows 10. |
| [CMake](https://cmake.org/download/) ≥ 3.28 | Tick *Add CMake to the PATH* during setup. |
| [Git for Windows](https://git-scm.com/download/win) | |

You do **not** need to install OBS, Qt or other libraries yourself: the first `cmake --preset` downloads the OBS 33.0.2 sources and the matching pre-built dependencies (versions and checksums in `buildspec.json`) into the `.deps` folder and builds `libobs`. That takes 10–30 minutes and a few GB of disk space once; later builds are fast.

In a normal **PowerShell** window:

```powershell
git clone https://github.com/Avacon00/camera-fps-meter.git
cd camera-fps-meter
cmake --preset windows-x64
cmake --build --preset windows-x64
ctest --test-dir build_x64 -C RelWithDebInfo     # automatic tests
```

**Install** – in a PowerShell window started *as administrator*, with OBS closed:

```powershell
cmake --install build_x64 --config RelWithDebInfo
```

This installs to `C:\ProgramData\obs-studio\plugins\camera-fps-meter\`, the same place as the ZIP.

**Common problems**

- *“… but no Windows SDK with that version was found”* → install that SDK with the Visual Studio Installer (see table).
- *“Could not create named generator Visual Studio 17 2022”* → the C++ workload of Visual Studio 2022 is missing.
- *Download errors during the first `cmake --preset`* → check the internet connection / proxy, delete the `.deps` folder and run it again.

## How it works

<div align="center">
<img src="docs/images/how-it-works.svg" width="720" alt="Pipeline: camera, OBS source, Camera FPS Meter filter, measuring core, dock / CSV / log">
</div>

- The filter sits on the camera source and compares a small **brightness grid (96 × 54 points)** of every frame with the previous one. It never changes the video.
- Frames that differ too little count as **repeats**. The threshold is not a fixed number: it is learned from the running camera (noise differs a lot between cameras), and if the data does not separate cleanly the plugin says **unsure**.
- **Arrival time** (not the source timestamp) is the time base, because timestamps are not reliable on every camera.
- The measuring core is plain C++ without any OBS dependency and has automatic tests, including real recordings.
- Cost: about **10 µs per frame** inside OBS (roughly 0.06 % of one CPU core at 60 FPS). The camera automation readout runs in a background thread, every 15 seconds.

### Is it accurate?

`tools/gegenprobe.py` is an independent counter-test. It plays videos with **known truth** in a separate OBS instance and compares:

| Test source (delivered / new) | Plugin says | Verdict |
|---|---|---|
| 60 / 60 | 60.0 / 60.0 | ✅ |
| 60 / 30 (30 fps repeated into 60) | 60.0 / 30.0 | ✅ |
| 60 / 24 (24 fps repeated into 60) | 60.0 / 24.0 | ✅ |
| 60 / 30 with noise on every frame | 60.0 / 30.0 | ✅ |
| 40 / 40 | 40.0 / 40.0 | ✅ |
| 60 / 60 but a nearly still picture | "unsure", range 0–60 (contains the truth) | ✅ honest |

These are file sources. Capture cards, mirrorless cameras, H.264/HEVC and PipeWire cameras are **not tested yet**.

## FAQ

**Does it change my video or add delay?** No. The filter only reads a few thousand pixels and returns the frame unchanged. With the *Turn measurement off* button (or the filter setting) it does nothing at all.

**Which sources work?** Sources that deliver frames asynchronously: cameras and capture cards. Not game capture or display capture.

**Why "unsure" instead of a number?** If a picture hardly changes, there is no way to tell a repeated frame from a new one. A made-up number would be worse than none.

**Does it work with OBS in German?** Yes. The dock is available in English and German and follows the OBS language.

**Where is my data?** Nowhere. Everything stays on your computer. CSV recordings are written only when you press *Start recording* (Linux: `~/.config/obs-studio/plugin_config/camera-fps-meter/recordings/`, Windows: `%APPDATA%\obs-studio\plugin_config\camera-fps-meter\recordings\`).

## Limitations

- **Linux first.** Tested on Pop!_OS with OBS 33.0.2 and a V4L2 webcam (MJPEG, 1080p60). **Windows 10/11 is an untested beta: it compiles and passes the automatic tests in CI, but has not been run in OBS yet** (the Windows camera-automation reading has never run against a real camera). macOS is untested and not built in CI.
- Reading focus/exposure/white balance works for V4L2 cameras (Linux) and DirectShow cameras (Windows, untested on real hardware; the exposure time in ms is Linux-only). Capture cards and cameras without these controls show the general hint only.
- Not tested yet: capture cards, DSLR/mirrorless cameras over HDMI, H.264/HEVC sources, PipeWire cameras, GPU frames.

## Help wanted

The most valuable thing you can do: **try it with your own hardware** and open an issue with what you see – especially capture cards (Elgato and others), mirrorless cameras with clean HDMI, and Windows. A CSV recording from the dock and the dock screenshot are perfect bug reports.

## License

GPL-2.0-or-later, see [LICENSE](LICENSE). Started from the [OBS plugin template](https://github.com/obsproject/obs-plugintemplate). The test framework [doctest](https://github.com/doctest/doctest) is included under the MIT license (`tests/third_party`).
