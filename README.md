# ArpeSeqLFOVST Pro

**Tempo-synced micro-timing, polymetric swing and movement for your audio.**

[![Download](https://img.shields.io/badge/Download-1.0.0-ffb347)](https://github.com/MetaGLSL3/ArpeSeqLFOVSTPro/releases/latest)
![Format](https://img.shields.io/badge/Format-VST3%20%7C%20Standalone-5bc8ff)
![Price](https://img.shields.io/badge/Price-Free-b8f26b)

![ArpeSeqLFOVST Pro main window](docs/images/main_window.png)

## Features

**Micro-timing**
- Delay modulation from 0 to 35 ms with click-free third-order Lagrange interpolation
- Swing from 50 to 75 % on each lane

**Polymeter**
- Three lanes (delay, filter, pan), each with 1 to 32 steps and its own subdivision, including triplets, quintuplets and septuplets

**Curves**
- Sine, triangle, saw, square, steps, Bezier, logistic map and Lorenz attractor
- Editable step bars and a live playhead

**Workflow**
- 16 factory presets, resizable window, keyboard access on every control

## Screenshots

![All three lanes running](docs/images/preset_chaos.png)

Three lanes with different lengths and shapes drifting against each other.

![About panel](docs/images/about.png)

License and third-party notices are available inside the plug-in.

## Download and install

1. Download `ArpeSeqLFOVSTPro-1.0.0-Setup.exe` from the [releases page](https://github.com/MetaGLSL3/ArpeSeqLFOVSTPro/releases/latest).
2. Run it and choose the VST3 plug-in, the standalone application, or both.
3. Rescan plug-ins in your host.

| Item | Location |
|---|---|
| VST3 plug-in | `C:\Program Files\Common Files\VST3` |
| Standalone application | `C:\Program Files\MetaGLSL\ArpeSeqLFOVST Pro` |
| Presets | `Documents\ArpeSeqLFOVST Pro\Presets` |

**Windows SmartScreen:** the installer is not signed. If Windows shows a warning, click **More info**, then **Run anyway**.

**Check your download:** compare the output of this command with the SHA-256 in the release notes.

```
Get-FileHash ArpeSeqLFOVSTPro-1.0.0-Setup.exe -Algorithm SHA256
```

## System requirements

| Item | Requirement |
|---|---|
| Operating system | Windows 10 1607 or later, 64-bit |
| Host | Any 64-bit VST3 host, or the standalone application |

## Quick start

**In a DAW:** insert ArpeSeqLFOVST Pro on a track, load a preset and press play.

**Standalone:** open **Options**, then **Audio/MIDI Settings**, choose your devices, clear the input mute and set the tempo.

## Documentation

- [User manual](docs/UserManual.md)
- [DAW setup](docs/DawSetup.md)
- [Changelog](CHANGELOG.md)

## Free of charge

ArpeSeqLFOVST Pro is free. There is no activation, trial period or license key.

## License

Free to use and to share at no charge, with attribution. Selling it is not allowed without written permission. See [LICENSE](LICENSE) and [NOTICE](NOTICE).

VST is a registered trademark of Steinberg Media Technologies GmbH.

## Building from source

Requirements: Visual Studio 2026 with the C++ desktop workload, CMake 4.2 or later, Python 3.

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Quality checks:

```
python Scripts/check_comments.py
cmake --preset asan
cmake --build --preset asan --target ASLTests
ctest --preset asan
python Scripts/validate_plugin.py --vst3-sdk <path to vst3sdk>
```

JUCE is fetched by CMake. If you modify, build or distribute the software, you must comply with the [JUCE license](https://juce.com/legal/juce-9-licence/) that applies to you.

---

Copyright (c) 2026 Patrick JAILLET - MetaGLSL
