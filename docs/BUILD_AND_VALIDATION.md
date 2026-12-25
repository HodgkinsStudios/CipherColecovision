# Building and validating CipherColecoVision

## Ubuntu / Linux

```bash
sudo apt-get update
sudo apt-get install build-essential cmake zlib1g-dev libsdl2-2.0-0 zenity
./build.sh
./build/CipherColecoVision
```

SDL2 is loaded at runtime; SDL2 development headers are not required. Cairo and GIO are optional runtime libraries. The Makefile also supports `make`, `make core`, `make headless` and `make tests`.

## Headless build

```bash
cmake -S . -B build-headless -DBUILD_HEADLESS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-headless --parallel
ctest --test-dir build-headless --output-on-failure
./build-headless/CipherColecoVision --bios /path/to/coleco.rom --headless 120 /path/to/game.col
```

Windows core/headless support is experimental and unverified; the desktop currently uses POSIX dynamic loading and is not supported on Windows. Windows and macOS desktop ports are planned; no release date is established.

## Validation scope

See [v0.1 validation](VALIDATION_01.md) and the [recorded compatibility report](COMPATIBILITY.md). Unit checks are not a physical hardware accuracy percentage.
