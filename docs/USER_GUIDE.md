# CipherColecoVision desktop user guide

## Getting started

Build and launch the emulator, select **Import BIOS...** and choose your own 8 KB OS7 BIOS. Open a `.col`, `.rom` or `.bin` cartridge using File or drag and drop.

## Desktop features

- **Light / Dark / System Appearance**: Auto-detects GNOME/GTK `color-scheme` via optional `libgio-2.0.so.0`; switchable in **Settings → Preferences → General**.
- **Optional Cairo Typography**: Dynamically loads `libcairo.so.2` for sans-serif text with an LRU texture cache, falling back to the embedded 5×7 bitmap font (force fallback with `CIPHERCV_BITMAP_FONT=1`).
- **Dynamic SDL2 Runtime Loading**: Loads `libSDL2-2.0.so.0` via `dlopen` — compiles and runs on Ubuntu without `libsdl2-dev` headers.
- **Top Menu Bar & Status Bar**: `File | Emulation | View | Settings | Tools | Help` with hover/selection highlights, nested submenus, radio/checkbox marks, full keyboard navigation (`Tab` / `Ctrl+F1`), and toggleable bottom status bar.
- **Tabbed Preferences Window**: `General`, `Video`, `Audio`, `Input`, `Emulation`, and `Hardware` tabs with scroll support and immediate apply (confirmation modal before changing NTSC/PAL while a ROM is loaded).
- **Remappable Controls**: Side-by-side P1/P2 keyboard & gamepad binding capture screen with hot-plug support, persisted in `desktop.ini`.
- **Rewind & Fast-Forward**: Hold `R` to rewind (zlib-compressed state ring buffer, 600 frames / 64 MB cap) and hold `T` to fast-forward (150%), plus `100%` / `50%` / `25%` speed presets.
- **TAS Recording / Playback**: Record and replay frame-accurate input movies (`.ccvtas`, `CCVTAS1` format with CRC32) from `Tools → TAS recording / playback`.
- **PNG Screenshots & Audio AC-Coupling**: `F12` saves zlib-compressed PNG screenshots; optional experimental 20 Hz RC high-pass filter on audio output.
- **BIOS Import & File Browser**: Dedicated **Import BIOS...** button on the welcome screen and `File` menu, plus drag-and-drop ROM loading and built-in fallback file browser (`F3`).

## Data and imported files

- **Linux**: `~/.local/share/HodgkinsStudios/CipherColecoVision/`
- **Windows (planned desktop port; data path defined)**: `%LOCALAPPDATA%\HodgkinsStudios\CipherColecoVision\`

```
CipherColecoVision/
├── config.ini              # Core/emulator settings, recent ROMs, save slot
├── desktop.ini             # Frontend theme, status bar, AC-audio, key/pad bindings
├── bios/
│   └── coleco.rom          # Imported 8 KB ColecoVision OS7 BIOS
├── states/
│   ├── <rom>.slotN.state   # Save states (slots 1–10)
│   └── <rom>.ccvtas        # TAS input movies
└── screenshots/
    └── <rom>_<frame>.png   # PNG screenshots
```

## Controls and hotkeys

| Action | Keys |
| :--- | :--- |
| P1 Move / Fire 1 / Fire 2 | Arrow Keys or `WASD` / `Z`, `Space`, `LCtrl` / `X`, `LShift` |
| P2 Move / Fire 1 / Fire 2 | `IJKL` / `U` / `Y` |
| SAC Fire 3 / Fire 4 | `V` / `B` |
| Spinner Left / Right | `Q` / `E` (or Mouse X in Roller mode) |
| Keypad `0–9`, `*`, `#` | `0–9`, `-`, `=` |
| Menu Bar Navigation | `Tab` / `Ctrl+F1` |
| Open ROM / File Browser | `O` / `F3` (or drag & drop) |
| Save / Load / Cycle Slot | `F5` / `F8` / `F7` |
| Cycle Controller Mode | `F6` (`STD` / `SAC` / `WHL`) |
| Rewind / Fast-Forward (150%) | Hold `R` / Hold `T` |
| Reset / Pause | `F9` / `P` |
| Fullscreen / Screenshot (PNG) | `F11` / `F12` |
| Mute / Volume | `M` / `[` and `]` |
| Shortcuts / ROM Info | `F1` / `F2` |
| Back / Exit Fullscreen | `Esc` |
