# Camera FPS Meter

**English** · [Deutsch](README.de.md)

An OBS Studio plugin that shows how many frames your camera **really** delivers, and how many of them contain **new** picture content.

Cameras often drop to 40 or 30 frames per second in low light or with a long exposure time, while OBS keeps showing "60 FPS". The plugin makes this visible live, inside OBS.

> **Status: early version 0.1.0, Linux only so far.** See [Limitations](#limitations).

## What it shows

- **Delivered** – frames per second that arrive from the source.
- **New** – frames per second that really contain new content (repeated frames are detected and not counted). If this cannot be told reliably, the dock shows a range or a question mark instead of a guessed number.
- **Target** – the frame rate you want (default: the output rate of OBS). A traffic light shows how far you are below it.
- **Frame strip** – the last second, one bar per tick: tall = new, short = repeat, outline = gap.
- **History** – the last 30 seconds with the target as a dashed line.
- **Drop alert** – the dock frame changes color and a message with the time stays until dismissed.
- **Hint (as a guess)** – e.g. "exposure time too long". On Linux with V4L2 cameras the plugin also reads (read-only) whether focus, exposure and white balance are manual or automatic, and the manual exposure time, and compares it with the frame time of your target.
- **On/off button** – turns the measurement off completely if you ever have problems. The filter then returns every frame untouched.
- **CSV recording** – one file per frame and one per second for later analysis.

## Install (Linux, OBS 33)

1. Build (see below) or take a release file.
2. Run `tools/install-user.sh`. It copies the plugin to  
   `~/.local/share/obs-studio/plugins/camera-fps-meter/camera-fps-meter.so` (+ `data/locale`).
3. Restart OBS.
4. Right-click your camera source → **Filters** → **Audio/Video Filters** → **Camera FPS Meter**.
5. Open the dock via the **Docks** menu → *Camera FPS Meter*.

The old location `~/.config/obs-studio/plugins/<name>/bin/64bit` is marked *legacy* by OBS 33 and should not be used.

## Build

Requirements: OBS Studio 33 development files (`libobs`, `obs-frontend-api`), Qt 6 (Widgets), CMake ≥ 3.28, a C++17 compiler, SIMDe (`libsimde-dev`).

```sh
cmake --preset ubuntu-x86_64
cmake --build build_x86_64
ctest --test-dir build_x86_64        # automatic tests (doctest)
tools/install-user.sh
```

## How it measures

The filter looks at every frame that arrives (arrival time from `os_gettime_ns`, because source timestamps are not reliable on all cameras) and compares a small brightness grid (96×54 points) with the previous frame. The measuring core is plain C++ without OBS dependencies and has automatic tests. Frames whose content differs too little are classed as repeats; the threshold is derived from the data of the running camera (no fixed value). The filter never changes the video.

`tools/gegenprobe.py` is an independent counter-test: it plays test videos with known truth (60 new, 30 repeated into 60, 24 into 60, noise, still image …) in a separate OBS instance and compares the plugin's numbers.

## Limitations

- **Linux first.** Tested on Pop!_OS with OBS 33.0.2 and a V4L2 webcam (MJPEG 1080p60). Windows is planned for 1.0 and **has not been built or tested yet**. macOS is untested.
- The camera automation/exposure readout works only for V4L2 cameras (Linux). Elsewhere the dock shows the general hint only.
- Not yet tested: capture cards, DSLR/mirrorless cameras over HDMI, H.264/HEVC sources, PipeWire cameras, GPU frames.
- The filter works on sources that deliver frames asynchronously (cameras, capture cards), not on game or display capture.
- The log lines and CSV headers are currently in German.

## Languages

The dock follows the OBS language (German and English, English as fallback).

## License

GPL-2.0-or-later, see [LICENSE](LICENSE). Started from the [OBS plugin template](https://github.com/obsproject/obs-plugintemplate).
