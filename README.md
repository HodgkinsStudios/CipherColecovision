<p align="center">
  <img src="assets/ciphercolecovision-logo.png" width="460" alt="CipherColecoVision logo" />
</p>
<h1 align="center">CipherColecoVision</h1>
<p align="center"><strong>ColecoVision emulation for Linux</strong><br />Independent C++17 core · SDL2 desktop frontend · Hardware testing</p>
<p align="center">
  <img alt="Version v0.1" src="https://img.shields.io/badge/version-v0.1-2563eb?style=flat-square" />
  <img alt="Linux" src="https://img.shields.io/badge/platform-Linux-475569?style=flat-square" />
  <img alt="C++17" src="https://img.shields.io/badge/language-C%2B%2B17-00599C?style=flat-square" />
  <a href="docs/COMPATIBILITY.md"><img alt="Recorded startup entries 296 of 303" src="https://img.shields.io/badge/startup-296%2F303-16803c?style=flat-square" /></a>
  <a href="docs/VALIDATION_01.md"><img alt="Unit checks 73 of 73" src="https://img.shields.io/badge/unit%20checks-73%2F73-16803c?style=flat-square" /></a>
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-64748b?style=flat-square" /></a>
</p>
<p align="center">
  <a href="https://github.com/HodgkinsStudios/CipherColecoVision/releases"><strong>Download</strong></a> ·
  <a href="docs/USER_GUIDE.md">User guide</a> ·
  <a href="docs/BUILD_AND_VALIDATION.md">Build from source</a> ·
  <a href="#documentation">Documentation</a> ·
  <a href="docs/RELEASE_01.md">Release notes</a> ·
  <a href="#compatibility">Compatibility</a>
</p>

## Overview

CipherColecoVision is an independent ColecoVision emulator by HodgkinsStudios, featuring a C++17 shared hardware core and an SDL2 desktop frontend for Ubuntu/Linux. It also supports headless execution for diagnostics.

| Recorded startup compatibility | Local unit checks |
| :---: | :---: |
| **97.7%** (296 / 303) | **73 / 73** |

**Platform support:** Linux (available), Windows and macOS (coming soon).

## Features

- Z80A CPU, TMS9918A/TMS9929A video, SN76489A sound, MegaCart and Super Game Module support.
- Standard, Super Action and Roller/Wheel controller modes.
- Shared core library, desktop and headless execution.
- Save states, rewind, fast-forward, TAS recording and PNG screenshots.

[Release notes](docs/RELEASE_01.md) · [Validation evidence](docs/VALIDATION_01.md) · [Changelog](CHANGELOG.md)

## Desktop experience

Six menus (File, Emulation, View, Settings, Tools and Help), Light/Dark/System appearance, tabbed preferences, keyboard and gamepad remapping, BIOS import, drag-and-drop ROM loading and optional Cairo typography.

[Desktop user guide](docs/USER_GUIDE.md)

## Compatibility

Compatibility testing used the ROM collection available to HodgkinsStudios at the time of testing. The collection is not exhaustive; additional games, regional releases, revisions, translations, prototypes and homebrew may remain untested. All reported compatibility percentages apply only to the tested collection.

| Status | Entries | Share |
| :--- | ---: | ---: |
| PASS | 296 | 97.69% |
| WARN | 4 | 1.32% |
| FAIL | 3 | 0.99% |
| **Total** | **303** | **100.00%** |

The recorded December 20, 2026 sweep report records 296/299 passing entries after excluding four non-game BIOS/diagnostic warnings. Two failed entries are reported bad dumps; one is a specialized controller test cartridge. A PASS indicates startup/entry, not complete gameplay. The results are historical and have not been independently reproduced for this documentation revision.

[Complete compatibility register](docs/COMPATIBILITY.md) · [CSV inventory](docs/COMPATIBILITY.csv)

## Hardware accuracy

| Subsystem | Implemented coverage |
| :--- | :--- |
| CPU | Z80A instruction families, interrupts and undocumented index registers |
| Video | TMS9918A/TMS9929A modes, sprites and NTSC/PAL timing |
| Audio | SN76489A and SGM AY-3-8910 |
| Memory | OS7 BIOS, mirrored RAM, MegaCart and SGM banking |
| Input | Standard keypad/joystick, Super Action and Roller/Wheel |
| Regression checks | 73/73 local unit checks |

Physical analog audio mixing, cycle-level VDP bus contention and exhaustive hardware verification remain outstanding. No universal hardware accuracy percentage is claimed.

## Build from source

```bash
sudo apt-get update
sudo apt-get install build-essential cmake zlib1g-dev libsdl2-2.0-0 zenity
./build.sh
./build/CipherColecoVision
```

Import your own 8 KB OS7 BIOS before opening a cartridge. Windows and macOS desktop support is not yet available.

## Documentation

| Document | Description |
| :--- | :--- |
| [User guide](docs/USER_GUIDE.md) | Setup, controls and storage |
| [Build and validation](docs/BUILD_AND_VALIDATION.md) | Build commands and testing |
| [Compatibility](docs/COMPATIBILITY.md) | Full 303-entry report |
| [Shared core interface](docs/PORTABLE_CORE_API.md) | C++ integration |
| [Release notes](docs/RELEASE_01.md) | Initial release scope |
| [Validation](docs/VALIDATION_01.md) | Evidence and limitations |
| [Contributing](CONTRIBUTING.md) | Development guidelines |

## License and notices

[MIT License](LICENSE) · [Notices and trademarks](NOTICE.md). Unofficial project, not affiliated with Coleco or its rights holders. No commercial ROMs or BIOS files are included.
