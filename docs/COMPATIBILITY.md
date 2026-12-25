# Compatibility, accuracy and validation — CipherColecoVision

**Recorded shared-library verification (2026-12-20): 296/303 entries passed (97.7% overall, 296/299 or 99.0% excluding non-game BIOS/diagnostic images).** The automated boot sweep ran against the compiled `libciphercolecovision_core.so` shared library using the standard OS7 BIOS (`BIOS.col`, 8,192 bytes, CRC32 `3AA93EF3`).

The results below are retained from the original sweep report. The ROM collection, BIOS and original sweep runner were unavailable for independent reproduction during release validation.

## Full-collection results

Compatibility testing used the ROM collection available to HodgkinsStudios at the time of testing. The collection is not exhaustive; additional games, regional releases, revisions, translations, prototypes and homebrew may remain untested. All reported compatibility percentages apply only to the tested collection.

| Result | Count |
| --- | ---: |
| Cartridge ROMs passed | 296/299 |
| Total passing entries | **296/303 (97.7%)** |
| Warnings (non-game BIOS / diagnostic) | 4 |
| Failures (bad dumps / hardware tester) | 3 |
| Load errors | 0 |

| Entry classification | Count |
| --- | ---: |
| Passing game / demo / prototype images | 296 |
| System BIOS images (`31 B9`) | 3 |
| Diagnostic ROM (`F3 ED`) | 1 |
| Reported bad dumps (`[b1]`) | 2 |
| Hardware test cartridge (NMI wait loop) | 1 |
| Total | 303 |

[Complete per-ROM compatibility table](#complete-rom-compatibility-table)

### Scope and methodology

- Extracted all 303 `.col`/`.rom`/`.bin` files from the tested `ColecoVision.zip` collection; zero files were excluded.
- Built the separated C++17 shared core library (`libciphercolecovision_core.so`) with `-std=c++17 -O2 -Wall -Wextra -Wpedantic` and linked the sweep runner dynamically against it.
- Mounted `BIOS.col` (8,192 bytes, CRC32 `3AA93EF3`) and executed each ROM independently from reset, checking for an active title screen, menu, or playable frame while advancing past BIOS splash screens.
- **PASS** means the ROM booted cleanly to an active title screen, menu, or playable frame without load errors. **WARN** identifies non-game system BIOS or diagnostic images with non-standard headers. **FAIL** identifies entries that did not produce an active game screen during the automated sweep.
- All CRC32 checksums are formatted as 8-character uppercase hexadecimal strings.
- This verifies boot/entry compatibility for the tested collection, not exhaustive worldwide dumps, full gameplay completion, or cycle-exact physical hardware behavior. ROMs and BIOS files are not distributed in this repository.

### Non-passing entries

1. `BC's Quest for Tires II - Grog's Revenge (1984) (32k) [b1].col` (`0EA6A6FC`, 32,768 bytes) — Reported bad dump (`[b1]`) with a corrupt title string. The clean `(32k).col` dump passes.
2. `Nim by Daniel Bienvenu (Nov 03) (2000) (PD) [b1].col` (`9B8F6DAD`, 6,934 bytes) — Truncated, non-standard bad dump (`[b1]`).
3. `Super Action Controller Test Cartridge (1983) (Nuvatec).col` (`EB6CB4D8`, 16,384 bytes) — Specialized hardware test cartridge that loops waiting on VBlank NMI (`PC=0x81A8`).

## Regression and accuracy baseline

| Validation | Result and scope |
| --- | --- |
| Automated unit tests | 73/73 passed (`CipherColecoVision_tests` linked against `libciphercolecovision_core.so`) |
| CPU | Zilog Z80A (`base`, `CB`, `ED`, `DD`, `FD`, `DDCB`, `FDCB`), undocumented `IXH`/`IXL`/`IYH`/`IYL`, exact `DAA`, `EI` delay, `HALT`, `NMI`, IM 0/1/2 |
| VDP | TMS9918A / TMS9929A Modes 0–3, 32 sprites (`8×8`/`16×16` + mag), Early Clock, collision `C`, first 5th-sprite index `5S`, optional flicker toggle |
| Audio | SN76489A PSG + SGM AY-3-8910 PSG, DC-blocker (~20 Hz), optional RC low-pass filter (~7.5 kHz), optional host AC-coupling |
| Memory & expansion | 8 KB BIOS, 1 KB mirrored SRAM, MegaCart banking (`0xFFC0–0xFFFF`), Super Game Module 32 KB RAM (`0x53`/`0x7F`) |
| Controllers | Standard joystick + active-low keypad matrix, Super Action Controller (Fire 3/4), Roller / Driving Wheel Gray-code spinner |
| Save states | Binary v3 format; 10 user slots plus host-side zlib rewind ring buffer and TAS movie format (`CCVTAS1`) |

## Hardware coverage and known limitations

- Z80A, TMS9918A/TMS9929A, SN76489A, AY-3-8910, MegaCart, and SGM memory banking are implemented inside `libciphercolecovision_core.so` (`core/`), completely decoupled from the frontend.
- The desktop frontend dynamically loads `libSDL2-2.0.so.0` (plus optional `libcairo.so.2` for sans-serif text and `libgio-2.0.so.0` for GNOME light/dark theme detection), eliminating any `libsdl2-dev` build-time requirement on Ubuntu.
- Physical analog audio mixing, cycle-level VDP bus contention, and exhaustive worldwide ROM dumps remain outside the scope of the automated sweep.

## Complete ROM compatibility table

| # | ROM | CRC32 | Size | Header | Frame | Status | Notes |
| ---: | --- | --- | ---: | --- | ---: | --- | --- |
| 1 | ColecoVision/2010 - The Graphic Action Game (1984) (Coleco).col | `C575A831` | 32768 | `AA 55` | 800 | **PASS** | — |
| 2 | ColecoVision/Adam's Musicbox Demo (1987) (Coleco).col | `164C8C26` | 24576 | `AA 55` | 800 | **PASS** | — |
| 3 | ColecoVision/Alcazar - The Forgotten Fortress (1985) (Activision).col | `9CC3FABC` | 16384 | `55 AA` | 80 | **PASS** | — |
| 4 | ColecoVision/Alphabet Zoo (1984) (Spinnaker).col | `4FFB4E8C` | 16384 | `55 AA` | 480 | **PASS** | — |
| 5 | ColecoVision/Amazing Bumpman (1986) (Telegames).col | `78A738AF` | 16384 | `55 AA` | 80 | **PASS** | — |
| 6 | ColecoVision/Antarctic Adventure (1984) (Konami)/Antarctic Adventure (1984) (Konami) (Prototype).col | `A66E5ED1` | 16384 | `55 AA` | 240 | **PASS** | — |
| 7 | ColecoVision/Antarctic Adventure (1984) (Konami)/Antarctic Adventure (1984) (Konami).col | `275C800E` | 16384 | `55 AA` | 80 | **PASS** | — |
| 8 | ColecoVision/Aquattack (1984) (Interphase)/Aquattack (1984) (Interphase) [a1].col | `947437EC` | 16384 | `55 AA` | 80 | **PASS** | — |
| 9 | ColecoVision/Aquattack (1984) (Interphase)/Aquattack (1984) (Interphase).col | `275A7013` | 16384 | `55 AA` | 80 | **PASS** | — |
| 10 | ColecoVision/Artillery Duel (1983) (Xonox).col | `ADFA09E2` | 16384 | `55 AA` | 360 | **PASS** | — |
| 11 | ColecoVision/BC's Quest for Tires (1983) (Sierravision)/BC's Quest for Tires (1983) (Sierravision) [a1].col | `D07D5E97` | 16384 | `55 AA` | 280 | **PASS** | — |
| 12 | ColecoVision/BC's Quest for Tires (1983) (Sierravision)/BC's Quest for Tires (1983) (Sierravision).col | `4359A3E5` | 16384 | `55 AA` | 280 | **PASS** | — |
| 13 | ColecoVision/BC's Quest for Tires II - Grog's Revenge (1984)/BC's Quest for Tires II - Grog's Revenge (1984) (24k) [a1].col | `9EBE5D98` | 24576 | `55 AA` | 80 | **PASS** | — |
| 14 | ColecoVision/BC's Quest for Tires II - Grog's Revenge (1984)/BC's Quest for Tires II - Grog's Revenge (1984) (32k) [b1].col | `0EA6A6FC` | 32768 | `55 AA` | 0 | **FAIL** | Bad dump (`[b1]`); clean `(32k).col` passes |
| 15 | ColecoVision/BC's Quest for Tires II - Grog's Revenge (1984)/BC's Quest for Tires II - Grog's Revenge (1984) (32k).col | `CA7FE4CE` | 32768 | `55 AA` | 80 | **PASS** | — |
| 16 | ColecoVision/Beamrider (1983) (Activision) [!].col | `2E8E9D42` | 16384 | `55 AA` | 280 | **PASS** | — |
| 17 | ColecoVision/Blockade Runner (1984) (Interphase).col | `DA29C284` | 16384 | `55 AA` | 80 | **PASS** | — |
| 18 | ColecoVision/Boulder Dash (1984) (Micro Fun, Telegames)/Boulder Dash (1984) (Micro Fun).col | `1796DE5E` | 16384 | `55 AA` | 80 | **PASS** | — |
| 19 | ColecoVision/Boulder Dash (1984) (Micro Fun, Telegames)/Boulder Dash (1984) (Telegames) [t1] (50 Men).col | `6E5C4B11` | 16384 | `55 AA` | 80 | **PASS** | — |
| 20 | ColecoVision/Boulder Dash (1984) (Micro Fun, Telegames)/Boulder Dash (1984) (Telegames) [t2] (9 Men).col | `5933AC18` | 16384 | `55 AA` | 80 | **PASS** | — |
| 21 | ColecoVision/Brain Strainers (1984) (Carousel).col | `829C967D` | 16384 | `AA 55` | 800 | **PASS** | — |
| 22 | ColecoVision/Buck Rogers - Planet of Zoom (1983) (Sega)/Buck Rogers - Planet of Zoom (1983) (Sega) [a1].col | `2E63D09E` | 32768 | `AA 55` | 840 | **PASS** | — |
| 23 | ColecoVision/Buck Rogers - Planet of Zoom (1983) (Sega)/Buck Rogers - Planet of Zoom (1983) (Sega).col | `1BAF661E` | 24576 | `AA 55` | 840 | **PASS** | — |
| 24 | ColecoVision/Bump 'N' Jump (1982-84) (Mattel, Data East)/Bump 'N' Jump (1982-84) (Data East).col | `002B22D4` | 24576 | `AA 55` | 800 | **PASS** | — |
| 25 | ColecoVision/Bump 'N' Jump (1982-84) (Mattel, Data East)/Bump 'N' Jump (1982-84) (Mattel) (Prototype).col | `EB498F97` | 16384 | `55 AA` | 120 | **PASS** | — |
| 26 | ColecoVision/Burgertime (1982-84) (Mattel, Data East)/Burgertime (1982-83) (Mattel) (Prototype).col | `E5C5EA20` | 16384 | `55 AA` | 80 | **PASS** | — |
| 27 | ColecoVision/Burgertime (1982-84) (Mattel, Data East)/Burgertime (1982-84) (Data East).col | `91346341` | 16384 | `AA 55` | 800 | **PASS** | — |
| 28 | ColecoVision/Cabbage Patch Kids - Adventure in the Park (1983)/Cabbage Patch Kids - Adventure in the Park (1983).col | `BEACBFF5` | 16384 | `AA 55` | 800 | **PASS** | — |
| 29 | ColecoVision/Cabbage Patch Kids - Adventure in the Park (1983)/Cabbage Patch Kids - Adventures in the Park (1983) (Proto).col | `F9D56307` | 16384 | `55 AA` | 80 | **PASS** | — |
| 30 | ColecoVision/Cabbage Patch Kids Picture Show (1984).col | `0C25AD84` | 24576 | `55 AA` | 80 | **PASS** | — |
| 31 | ColecoVision/Campaign '84 (1983) (Sunrise).col | `72ACEAC7` | 16384 | `55 AA` | 80 | **PASS** | — |
| 32 | ColecoVision/Carnival (1982)/Carnival (1982) [a1].col | `D568C4C5` | 16384 | `AA 55` | 800 | **PASS** | — |
| 33 | ColecoVision/Carnival (1982)/Carnival (1982).col | `32BFF3F3` | 16384 | `AA 55` | 800 | **PASS** | — |
| 34 | ColecoVision/Centipede (1983) (Atarisoft).col | `17EDBFD4` | 16384 | `55 AA` | 80 | **PASS** | — |
| 35 | ColecoVision/Choplifter (1982-84) (Broderbund)/Choplifter (1982-84) (Broderbund) [b1].col | `E7A1FF9F` | 16384 | `AA 55` | 800 | **PASS** | — |
| 36 | ColecoVision/Choplifter (1982-84) (Broderbund)/Choplifter (1982-84) (Broderbund).col | `030E0D48` | 16384 | `AA 55` | 800 | **PASS** | — |
| 37 | ColecoVision/Chuck Norris - Super Kicks (1983) (Xonox).col | `73E96E53` | 16384 | `55 AA` | 80 | **PASS** | — |
| 38 | ColecoVision/ColecoVision BIOS (1982)/ColecoVision BIOS (1982) [h1] (no title delay).col | `66CDA476` | 8192 | `31 B9` | 800 | **WARN** | System BIOS image (header `31 B9`) |
| 39 | ColecoVision/ColecoVision BIOS (1982)/ColecoVision BIOS (1982) [h2] (different font).col | `39BB16FC` | 8192 | `31 B9` | 800 | **WARN** | System BIOS image (header `31 B9`) |
| 40 | ColecoVision/ColecoVision BIOS (1982)/ColecoVision BIOS (1982).col | `3AA93EF3` | 8192 | `31 B9` | 800 | **WARN** | System BIOS image (header `31 B9`) |
| 41 | ColecoVision/ColecoVision Monitor Test (1982).col | `71AE16ED` | 16384 | `F3 ED` | 800 | **WARN** | Diagnostic ROM (header `F3 ED`) |
| 42 | ColecoVision/Congo Bongo (1984).col | `DDAFB16F` | 24576 | `AA 55` | 800 | **PASS** | — |
| 43 | ColecoVision/Cosmic Avenger (1982) (Universal)/Cosmic Avenger (1982) (Universal) [a1].col | `39D4215B` | 16384 | `AA 55` | 800 | **PASS** | — |
| 44 | ColecoVision/Cosmic Avenger (1982) (Universal)/Cosmic Avenger (1982) (Universal).col | `14D6CED6` | 16384 | `AA 55` | 800 | **PASS** | — |
| 45 | ColecoVision/Cosmic Crisis (1983) (Bit Corp).col | `3A581CAE` | 32768 | `AA 55` | 920 | **PASS** | — |
| 46 | ColecoVision/Dam Busters, The (1984).col | `C75FAD5A` | 32768 | `55 AA` | 80 | **PASS** | — |
| 47 | ColecoVision/Dance Fantasy (1984) (Fisher-Price).col | `BFF86A98` | 8192 | `55 AA` | 80 | **PASS** | — |
| 48 | ColecoVision/Decathlon (1983) (Activision).col | `614BB621` | 16384 | `55 AA` | 200 | **PASS** | — |
| 49 | ColecoVision/Defender (1983) (Atarisoft).col | `FFD16997` | 24576 | `55 AA` | 80 | **PASS** | — |
| 50 | ColecoVision/Destructor (1984) (Coleco).col | `56C358A6` | 32768 | `AA 55` | 800 | **PASS** | — |
| 51 | ColecoVision/Dig Dug (1983) (Atarisoft)/Dig Dug (1983) (Atarisoft) (Prototype) [o1].col | `1FE02BBC` | 25088 | `55 AA` | 360 | **PASS** | — |
| 52 | ColecoVision/Dig Dug (1983) (Atarisoft)/Dig Dug (1983) (Atarisoft) (Prototype).col | `1038E0A1` | 24576 | `55 AA` | 360 | **PASS** | — |
| 53 | ColecoVision/Donkey Kong (1982)/Donkey Kong (1982).col | `3C77198C` | 16384 | `AA 55` | 800 | **PASS** | — |
| 54 | ColecoVision/Donkey Kong (1982)/Donkey Kong for Adam (1982).col | `94C4CD4A` | 24576 | `AA 55` | 800 | **PASS** | — |
| 55 | ColecoVision/Donkey Kong Jr (1982-83).col | `FD11508D` | 16384 | `AA 55` | 800 | **PASS** | — |
| 56 | ColecoVision/Dr. Seuss's Fix-Up The Mix-Up Puzzler (1984) (Coleco).col | `109699E2` | 16384 | `AA 55` | 800 | **PASS** | — |
| 57 | ColecoVision/DragonFire (1984) (Imagic).col | `DCB8F9E8` | 16384 | `AA 55` | 1120 | **PASS** | — |
| 58 | ColecoVision/Dukes of Hazzard, The (1984) (Warner Bros).col | `4025AC94` | 32768 | `AA 55` | 800 | **PASS** | — |
| 59 | ColecoVision/Escape From The Mind Master (1983) (Starpath) (Prototype).col | `3678AB6F` | 16384 | `55 AA` | 80 | **PASS** | — |
| 60 | ColecoVision/Evolution (1983) (Sydney).col | `DFF01CF7` | 16384 | `55 AA` | 200 | **PASS** | — |
| 61 | ColecoVision/Facemaker (1983) (Spinnaker)/Facemaker (1983) (Spinnaker) [!].col | `EC9DFB07` | 8192 | `55 AA` | 280 | **PASS** | — |
| 62 | ColecoVision/Facemaker (1983) (Spinnaker)/Facemaker (1983) (Spinnaker) [b1].col | `448FED54` | 8192 | `55 AA` | 80 | **PASS** | — |
| 63 | ColecoVision/Fall Guy (1983) (20th Century Fox) (Prototype).col | `1BED9C5B` | 28672 | `55 AA` | 200 | **PASS** | — |
| 64 | ColecoVision/Fathom (1983) (Imagic).col | `9EB58823` | 16384 | `AA 55` | 800 | **PASS** | — |
| 65 | ColecoVision/Final Test Cartridge (19xx).col | `48FF87CF` | 8192 | `55 AA` | 360 | **PASS** | — |
| 66 | ColecoVision/Flipper Slipper (1983) (Spectravideo).col | `7E97A22E` | 16384 | `55 AA` | 240 | **PASS** | — |
| 67 | ColecoVision/Fortune Builder (1984) (Circuits and Systems).col | `65BBBCB4` | 32768 | `AA 55` | 840 | **PASS** | — |
| 68 | ColecoVision/Fraction Fever (1983) (Spinnaker).col | `964DB3BC` | 8192 | `55 AA` | 440 | **PASS** | — |
| 69 | ColecoVision/Frantic Freddy (1983) (Spectravideo).col | `8615C6E8` | 16384 | `55 AA` | 240 | **PASS** | — |
| 70 | ColecoVision/Frenzy! (1982-83)/Frenzy! (1982-83) [a1].col | `960616AF` | 24576 | `AA 55` | 800 | **PASS** | — |
| 71 | ColecoVision/Frenzy! (1982-83)/Frenzy! (1982-83).col | `BF1CCF04` | 24576 | `AA 55` | 800 | **PASS** | — |
| 72 | ColecoVision/Frogger (1982-83) (Parker Bros)/Frogger (1982-83) (Parker Bros) [o1].col | `32B95BE0` | 16384 | `55 AA` | 80 | **PASS** | — |
| 73 | ColecoVision/Frogger (1982-83) (Parker Bros)/Frogger (1982-83) (Parker Bros).col | `798002A2` | 12288 | `55 AA` | 80 | **PASS** | — |
| 74 | ColecoVision/Frogger II - ThreeDeep! (1984) (Parker Bros).col | `04405423` | 16384 | `55 AA` | 80 | **PASS** | — |
| 75 | ColecoVision/Frontline (1983) (Taito)/Frontline (1983) (Taito) [a1].col | `08990B8F` | 32768 | `AA 55` | 800 | **PASS** | — |
| 76 | ColecoVision/Frontline (1983) (Taito)/Frontline (1983) (Taito).col | `9C551386` | 24576 | `AA 55` | 800 | **PASS** | — |
| 77 | ColecoVision/Galaxian (1983) (Atarisoft)/Galaxian (1983) (Atarisoft) [a1].col | `987BC7AC` | 32768 | `55 AA` | 440 | **PASS** | — |
| 78 | ColecoVision/Galaxian (1983) (Atarisoft)/Galaxian (1983) (Atarisoft) [a2].col | `6A7A162A` | 20480 | `55 AA` | 440 | **PASS** | — |
| 79 | ColecoVision/Galaxian (1983) (Atarisoft)/Galaxian (1983) (Atarisoft) [a3].col | `518F84E8` | 32768 | `55 AA` | 440 | **PASS** | — |
| 80 | ColecoVision/Galaxian (1983) (Atarisoft)/Galaxian (1983) (Atarisoft).col | `3F18BA6C` | 24576 | `55 AA` | 440 | **PASS** | — |
| 81 | ColecoVision/Gateway to Apshai (1984) (Epyx).col | `0726B64D` | 16384 | `55 AA` | 80 | **PASS** | — |
| 82 | ColecoVision/Gorf (1981-83) (Midway)/Gorf (1981-83) (Midway) [b1].col | `074EA085` | 16384 | `AA 55` | 800 | **PASS** | — |
| 83 | ColecoVision/Gorf (1981-83) (Midway)/Gorf (1981-83) (Midway).col | `FF46BECC` | 16384 | `AA 55` | 800 | **PASS** | — |
| 84 | ColecoVision/Gust Buster (1983) (Sunrise).col | `F2CAC67C` | 16384 | `55 AA` | 80 | **PASS** | — |
| 85 | ColecoVision/Gyruss (1984) (Parker Bros).col | `B4EF0F1F` | 16384 | `55 AA` | 280 | **PASS** | — |
| 86 | ColecoVision/H.E.R.O. (1984) (Activision).col | `685AB9B5` | 16384 | `55 AA` | 360 | **PASS** | — |
| 87 | ColecoVision/Heist, The (1983) (Micro Fun)/Heist, The (1983) (Micro Fun) [a1].col | `866849D1` | 32768 | `55 AA` | 120 | **PASS** | — |
| 88 | ColecoVision/Heist, The (1983) (Micro Fun)/Heist, The (1983) (Micro Fun) [t1] (50 Men).col | `BC3B9F78` | 24576 | `55 AA` | 120 | **PASS** | — |
| 89 | ColecoVision/Heist, The (1983) (Micro Fun)/Heist, The (1983) (Micro Fun) [t2] (8 Men).col | `B0F5DCB4` | 24576 | `55 AA` | 120 | **PASS** | — |
| 90 | ColecoVision/Heist, The (1983) (Micro Fun)/Heist, The (1983) (Micro Fun).col | `6F2E2D84` | 24576 | `55 AA` | 120 | **PASS** | — |
| 91 | ColecoVision/Illusions (1984) (Nice Ideas)/Illusions (1984) (Nice Ideas) [b1].col | `C9893041` | 16384 | `AA 55` | 800 | **PASS** | — |
| 92 | ColecoVision/Illusions (1984) (Nice Ideas)/Illusions (1984) (Nice Ideas).col | `2787516D` | 16384 | `AA 55` | 800 | **PASS** | — |
| 93 | ColecoVision/Its Only Rock 'N' Roll (1984) (Xonox).col | `CC43EBF7` | 16384 | `55 AA` | 120 | **PASS** | — |
| 94 | ColecoVision/James Bond 007 (1984) (Parker Bros).col | `3004A253` | 16384 | `55 AA` | 80 | **PASS** | — |
| 95 | ColecoVision/Joust (1983) (Atarisoft) (Prototype).col | `52228000` | 24576 | `55 AA` | 80 | **PASS** | — |
| 96 | ColecoVision/Juke Box (1984) (Spinnaker).col | `A5511418` | 8192 | `55 AA` | 320 | **PASS** | — |
| 97 | ColecoVision/Jumpman Junior (1984) (Epyx)/JBulman Junior (Jumpman Jr. Hack) by Daniel Bienvenu (1997).col | `BA0434F1` | 16384 | `55 AA` | 80 | **PASS** | — |
| 98 | ColecoVision/Jumpman Junior (1984) (Epyx)/Jumpman Junior (1984) (Epyx) [a1].col | `9528949A` | 16384 | `55 AA` | 80 | **PASS** | — |
| 99 | ColecoVision/Jumpman Junior (1984) (Epyx)/Jumpman Junior (1984) (Epyx).col | `060C69E8` | 16384 | `55 AA` | 80 | **PASS** | — |
| 100 | ColecoVision/Jungle Hunt (1983) (Atarisoft).col | `E8858484` | 24576 | `55 AA` | 80 | **PASS** | — |
| 101 | ColecoVision/Ken Uston's Blackjack-Poker (1983)/Ken Uston's Blackjack-Poker (1983) [b1].col | `1F5F8571` | 16384 | `AA 55` | 800 | **PASS** | — |
| 102 | ColecoVision/Ken Uston's Blackjack-Poker (1983)/Ken Uston's Blackjack-Poker (1983).col | `8C7B7803` | 16384 | `AA 55` | 800 | **PASS** | — |
| 103 | ColecoVision/Keystone Kapers (1983-84) (Activision).col | `FAD8D414` | 16384 | `55 AA` | 400 | **PASS** | — |
| 104 | ColecoVision/Lady Bug (1982) (Universal).col | `2C3097B8` | 16384 | `AA 55` | 800 | **PASS** | — |
| 105 | ColecoVision/Learning With Leeper (1983) (Sierravision) [!].col | `1641044F` | 16384 | `55 AA` | 80 | **PASS** | — |
| 106 | ColecoVision/Linking Logic (1984) (Fisher-Price).col | `918F12C0` | 8192 | `55 AA` | 80 | **PASS** | — |
| 107 | ColecoVision/Logic Levels (1984) (Fisher-Price).col | `C28D7062` | 16384 | `55 AA` | 80 | **PASS** | — |
| 108 | ColecoVision/Looping (1983) (Venture Line)/Looping (1983) (Venture Line) [b1].col | `472F8CF6` | 16384 | `AA 55` | 800 | **PASS** | — |
| 109 | ColecoVision/Looping (1983) (Venture Line)/Looping (1983) (Venture Line).col | `6A2D637B` | 16384 | `AA 55` | 800 | **PASS** | — |
| 110 | ColecoVision/M.A.S.H. (1983) (20th Century Fox) (Prototype).col | `FC95B302` | 16384 | `55 AA` | 80 | **PASS** | — |
| 111 | ColecoVision/Matt Patrol (1984) (Atarisoft) (Prototype).col | `90007079` | 32768 | `55 AA` | 240 | **PASS** | — |
| 112 | ColecoVision/Memory Manor (1984) (Fisher-Price)/Memory Manor (1984) (Fisher-Price) [o1].col | `861C9825` | 16384 | `55 AA` | 440 | **PASS** | — |
| 113 | ColecoVision/Memory Manor (1984) (Fisher-Price)/Memory Manor (1984) (Fisher-Price).col | `BAB520EA` | 8192 | `55 AA` | 440 | **PASS** | — |
| 114 | ColecoVision/Meteoric Shower (1983) (Bit Corp).col | `3BEFFC06` | 16384 | `AA 55` | 1000 | **PASS** | — |
| 115 | ColecoVision/Miner 2049er (1983) (Micro Fun)/Miner 2049er (1983) (Micro Fun) [a1].col | `B24F10FD` | 24576 | `55 AA` | 80 | **PASS** | — |
| 116 | ColecoVision/Miner 2049er (1983) (Micro Fun)/Miner 2049er (1983) (Micro Fun) [t1] (50 Men).col | `A838C819` | 24576 | `55 AA` | 80 | **PASS** | — |
| 117 | ColecoVision/Miner 2049er (1983) (Micro Fun)/Miner 2049er (1983) (Micro Fun) [t2] (8 Men).col | `223C4926` | 24576 | `55 AA` | 80 | **PASS** | — |
| 118 | ColecoVision/Miner 2049er (1983) (Micro Fun)/Miner 2049er (1983) (Micro Fun).col | `71D1BD4D` | 24576 | `55 AA` | 80 | **PASS** | — |
| 119 | ColecoVision/Monkey Academy (1984) (Konami)/Monkey Academy (1984) (Konami) (Prototype).col | `D1E8DF85` | 16384 | `55 AA` | 360 | **PASS** | — |
| 120 | ColecoVision/Monkey Academy (1984) (Konami)/Monkey Academy (1984) (Konami) [o1].col | `26FD822A` | 32768 | `55 AA` | 80 | **PASS** | — |
| 121 | ColecoVision/Monkey Academy (1984) (Konami)/Monkey Academy (1984) (Konami).col | `F06592BF` | 24576 | `55 AA` | 80 | **PASS** | — |
| 122 | ColecoVision/Montezuma's Revenge (1984) (Parker Bros).col | `0BD9D073` | 16384 | `55 AA` | 80 | **PASS** | — |
| 123 | ColecoVision/Moonsweeper (1983) (Imagic)/Moonsweeper (1983) (Imagic) [a1].col | `C521BCAD` | 16384 | `AA 55` | 800 | **PASS** | — |
| 124 | ColecoVision/Moonsweeper (1983) (Imagic)/Moonsweeper (1983) (Imagic).col | `8A303F5A` | 16384 | `AA 55` | 800 | **PASS** | — |
| 125 | ColecoVision/Motocross Racer (1984) (Xonox)/Motocross Racer (1984) (Xonox) [a1].col | `0F4D800A` | 16384 | `55 AA` | 80 | **PASS** | — |
| 126 | ColecoVision/Motocross Racer (1984) (Xonox)/Motocross Racer (1984) (Xonox).col | `935EBE62` | 16384 | `55 AA` | 80 | **PASS** | — |
| 127 | ColecoVision/Mountain King (1983-84) (Sunrise)/Mountain King (1983-84) (Sunrise) [!].col | `D8D73246` | 16384 | `55 AA` | 80 | **PASS** | — |
| 128 | ColecoVision/Mountain King (1983-84) (Sunrise)/Mountain King (1983-84) (Sunrise) [a1].col | `C173BBEC` | 16384 | `55 AA` | 80 | **PASS** | — |
| 129 | ColecoVision/Mousetrap (1982) (Exidy)/Mousetrap (1982) (Exidy) [o1].col | `FD8B79B3` | 16384 | `AA 55` | 800 | **PASS** | — |
| 130 | ColecoVision/Mousetrap (1982) (Exidy)/Mousetrap (1982) (Exidy).col | `DE47C29F` | 12288 | `AA 55` | 800 | **PASS** | — |
| 131 | ColecoVision/Mr. Do! (1983) (Universal)/Mr. Do! (1983) (Universal) [a1].col | `D53E4BDF` | 24576 | `AA 55` | 800 | **PASS** | — |
| 132 | ColecoVision/Mr. Do! (1983) (Universal)/Mr. Do! (1983) (Universal).col | `461AB6AD` | 24576 | `AA 55` | 800 | **PASS** | — |
| 133 | ColecoVision/Mr. Do's Castle (1983) (Parker Bros)/Mr. Do's Castle (1983) (Parker Bros) [b1].col | `546F2C54` | 12288 | `55 AA` | 80 | **PASS** | — |
| 134 | ColecoVision/Mr. Do's Castle (1983) (Parker Bros)/Mr. Do's Castle (1983) (Parker Bros).col | `EF7E9562` | 16384 | `55 AA` | 80 | **PASS** | — |
| 135 | ColecoVision/Ms. Space Fury (Digital Press) (2001).col | `DFFD8CB4` | 32256 | `55 AA` | 80 | **PASS** | — |
| 136 | ColecoVision/Nova Blast (1983) (Imagic)/Nova Blast (1983) (Imagic) [!].col | `EA06F585` | 16384 | `AA 55` | 800 | **PASS** | — |
| 137 | ColecoVision/Nova Blast (1983) (Imagic)/Nova Blast (1983) (Imagic) [a1][!].col | `3AF1B5F7` | 16384 | `55 AA` | 80 | **PASS** | — |
| 138 | ColecoVision/Oil's Well (1984) (Sierravision)/Oil's Well (1984) (Sierravision) [b1].col | `D2256B6C` | 16384 | `55 AA` | 80 | **PASS** | — |
| 139 | ColecoVision/Oil's Well (1984) (Sierravision)/Oil's Well (1984) (Sierravision).col | `ADD10242` | 16384 | `55 AA` | 80 | **PASS** | — |
| 140 | ColecoVision/Omega Race (1981-83) (Midway).col | `9921ECB5` | 16384 | `AA 55` | 800 | **PASS** | — |
| 141 | ColecoVision/One on One Basketball (1984) (Micro Fun).col | `17C77C3A` | 24576 | `55 AA` | 80 | **PASS** | — |
| 142 | ColecoVision/Pac-Man (1983) (Atarisoft)/Pac-Man (1983) (Atarisoft) (Prototype) [o1].col | `1C7C99D8` | 16896 | `55 AA` | 480 | **PASS** | — |
| 143 | ColecoVision/Pac-Man (1983) (Atarisoft)/Pac-Man (1983) (Atarisoft) (Prototype).col | `A40A07E8` | 16384 | `55 AA` | 480 | **PASS** | — |
| 144 | ColecoVision/Pepper II (1983) (Exidy).col | `53B85E20` | 16384 | `AA 55` | 800 | **PASS** | — |
| 145 | ColecoVision/Pitfall II - Lost Caverns (1983-84) (Activision).col | `851A455F` | 16384 | `55 AA` | 80 | **PASS** | — |
| 146 | ColecoVision/Pitfall! (1983) (Activision)/Pitfall! (1983) (Activision) [!].col | `D4F180DF` | 16384 | `55 AA` | 480 | **PASS** | — |
| 147 | ColecoVision/Pitfall! (1983) (Activision)/Pitfall! (1983) (Activision) [b1].col | `312AE55A` | 16384 | `55 AA` | 480 | **PASS** | — |
| 148 | ColecoVision/Pitstop (1983) (Epyx)/Pitstop (1983) (Epyx) [a1].col | `81BE4F55` | 16384 | `55 AA` | 80 | **PASS** | — |
| 149 | ColecoVision/Pitstop (1983) (Epyx)/Pitstop (1983) (Epyx) [a2].col | `1E455299` | 16384 | `55 AA` | 80 | **PASS** | — |
| 150 | ColecoVision/Pitstop (1983) (Epyx)/Pitstop (1983) (Epyx).col | `E627FCF0` | 16384 | `55 AA` | 80 | **PASS** | — |
| 151 | ColecoVision/Popeye (1983) (Parker Bros)/Popeye (1983) (Parker Bros) [a1].col | `3EF1D0EE` | 16384 | `55 AA` | 80 | **PASS** | — |
| 152 | ColecoVision/Popeye (1983) (Parker Bros)/Popeye (1983) (Parker Bros).col | `A095454D` | 16384 | `55 AA` | 80 | **PASS** | — |
| 153 | ColecoVision/Porky's (1983) (20th Century Fox) (Prototype).col | `46FC1C00` | 16384 | `55 AA` | 280 | **PASS** | — |
| 154 | ColecoVision/Power Lords - Quest for Volcan (1983) (Prototype).col | `CAA61D8D` | 32768 | `55 AA` | 240 | **PASS** | — |
| 155 | ColecoVision/Public Domain/Adventurium3 Demo (2000) (PD).col | `6CD063AA` | 14464 | `55 AA` | 80 | **PASS** | — |
| 156 | ColecoVision/Public Domain/Air Battle V0.4 by Daniel Bienvenu (July 10) (2000) (PD).col | `7C66ABA6` | 23808 | `55 AA` | 80 | **PASS** | — |
| 157 | ColecoVision/Public Domain/Amazing Snake Beta 4 by Serge-Eric Tremblay (2001) (PD).col | `AF01E7DD` | 29952 | `55 AA` | 400 | **PASS** | — |
| 158 | ColecoVision/Public Domain/Amazing Snake Beta 5 by Serge-Eric Tremblay (2001) (PD).col | `5BA1A6C8` | 31744 | `55 AA` | 400 | **PASS** | — |
| 159 | ColecoVision/Public Domain/Amazing Snake Beta X by Serge-Eric Tremblay (2001) (PD).col | `7DA41B23` | 19200 | `55 AA` | 400 | **PASS** | — |
| 160 | ColecoVision/Public Domain/BUsTin-Out Demo 0.5 by Daniel Bienvenu (2000) (PD).col | `C74766D8` | 32384 | `55 AA` | 80 | **PASS** | — |
| 161 | ColecoVision/Public Domain/BUsTin-Out Volume 0 by Daniel Bienvenu (2000) (PD).col | `EDCA3A1F` | 32768 | `55 AA` | 80 | **PASS** | — |
| 162 | ColecoVision/Public Domain/BUsTin-Out Volume 1 by Daniel Bienvenu (2000) (PD).col | `97B601A2` | 32768 | `55 AA` | 80 | **PASS** | — |
| 163 | ColecoVision/Public Domain/BUsTin-Out Volume 2 by Daniel Bienvenu (2000) (PD).col | `E12CCC1E` | 32640 | `55 AA` | 80 | **PASS** | — |
| 164 | ColecoVision/Public Domain/BUsTin-Out Volume 3 by Daniel Bienvenu (2000) (PD).col | `C3A925AF` | 32768 | `55 AA` | 80 | **PASS** | — |
| 165 | ColecoVision/Public Domain/Bejeweled Demo by Daniel Bienvenu (2001) (PD).col | `1BA0688F` | 16640 | `55 AA` | 80 | **PASS** | — |
| 166 | ColecoVision/Public Domain/Breakout Paddle Demo by Daniel Bienvenu (Feb 12) (2001) (PD).col | `8FD90A28` | 9600 | `55 AA` | 80 | **PASS** | — |
| 167 | ColecoVision/Public Domain/Breakout by Daniel Bienvenu (Feb 02) (1999) (PD).col | `B05FB3EC` | 13696 | `55 AA` | 80 | **PASS** | — |
| 168 | ColecoVision/Public Domain/Chateau du Dragon, Le by Daniel Bienvenu (2001) (PD).col | `43478ADF` | 9088 | `55 AA` | 80 | **PASS** | — |
| 169 | ColecoVision/Public Domain/Christmas Demo by Daniel Bienvenu (Dec 25) (2001) (PD).col | `A23A566C` | 16896 | `55 AA` | 280 | **PASS** | — |
| 170 | ColecoVision/Public Domain/ColecoVision Noise Generator by Marcel de Kogel (1996) (PD).col | `95051633` | 8192 | `55 AA` | 80 | **PASS** | — |
| 171 | ColecoVision/Public Domain/Cosmo Challenge by Marcel de Kogel (1997) (PD).col | `43933306` | 21632 | `55 AA` | 80 | **PASS** | — |
| 172 | ColecoVision/Public Domain/Cosmo Challenge-Trainer Menu by Marcel de Kogel (1997) (PD).col | `55EE8840` | 8576 | `55 AA` | 80 | **PASS** | — |
| 173 | ColecoVision/Public Domain/Cosmo Fighter 2 by Marcel de Kogel (1996-97) (PD).col | `D93A7DC2` | 16384 | `55 AA` | 240 | **PASS** | — |
| 174 | ColecoVision/Public Domain/Cosmo Fighter 3 Demo by Marcel de Kogel (2001) (PD).col | `901C8512` | 31744 | `55 AA` | 80 | **PASS** | — |
| 175 | ColecoVision/Public Domain/Cosmo Trainer by Marcel de Kogel (1997) (PD).col | `7BA2F186` | 21376 | `55 AA` | 80 | **PASS** | — |
| 176 | ColecoVision/Public Domain/Dacman (Aug 01) by Daniel Bienvenu (2000) (PD).col | `5E4B3E68` | 22400 | `55 AA` | 80 | **PASS** | — |
| 177 | ColecoVision/Public Domain/Dacman (Aug 08) by Daniel Bienvenu (2000) (PD).col | `3EE7A705` | 24576 | `55 AA` | 80 | **PASS** | — |
| 178 | ColecoVision/Public Domain/Dacman (Aug 16) by Daniel Bienvenu (2000) (PD).col | `9A46EF8D` | 24576 | `55 AA` | 80 | **PASS** | — |
| 179 | ColecoVision/Public Domain/Dacman (Jul 12) by Daniel Bienvenu (2000) (PD).col | `07C68567` | 5504 | `55 AA` | 80 | **PASS** | — |
| 180 | ColecoVision/Public Domain/Dacman (Jul 16) by Daniel Bienvenu (2000) (PD).col | `22F8A86B` | 14208 | `55 AA` | 80 | **PASS** | — |
| 181 | ColecoVision/Public Domain/Dacman (Jul 17) by Daniel Bienvenu (2000) (PD).col | `62CFDB1F` | 14080 | `55 AA` | 80 | **PASS** | — |
| 182 | ColecoVision/Public Domain/Dacman (Jul 18) by Daniel Bienvenu (2000) (PD).col | `02DD4C68` | 16256 | `55 AA` | 80 | **PASS** | — |
| 183 | ColecoVision/Public Domain/Dacman (Jul 19) by Daniel Bienvenu (2000) (PD).col | `CDC4A7CC` | 17664 | `55 AA` | 80 | **PASS** | — |
| 184 | ColecoVision/Public Domain/Dacman (Jul 22) by Daniel Bienvenu (2000) (PD).col | `C20FBF76` | 22272 | `55 AA` | 80 | **PASS** | — |
| 185 | ColecoVision/Public Domain/Dacman (Jul 28) by Daniel Bienvenu (2000) (PD).col | `A67F0339` | 22272 | `55 AA` | 80 | **PASS** | — |
| 186 | ColecoVision/Public Domain/Dacman (Jul 29) by Daniel Bienvenu (2000) (PD).col | `E829EF78` | 22272 | `55 AA` | 80 | **PASS** | — |
| 187 | ColecoVision/Public Domain/Demon2 Demo by Yannick Proulx (2001) (PD).col | `B3B3F3FE` | 8262 | `55 AA` | 160 | **PASS** | — |
| 188 | ColecoVision/Public Domain/Happy Halloween by Daniel Bienvenu (2001) (PD).col | `527AE3AC` | 13824 | `55 AA` | 80 | **PASS** | — |
| 189 | ColecoVision/Public Domain/Kevtris by Kevin Horton (1996) (PD) [a1].col | `4E8DFC3C` | 16384 | `55 AA` | 80 | **PASS** | — |
| 190 | ColecoVision/Public Domain/Kevtris by Kevin Horton (1996) (PD).col | `819A06E5` | 16384 | `55 AA` | 80 | **PASS** | — |
| 191 | ColecoVision/Public Domain/Kill Barney in Tokyo by Daniel Bienvenu (1997) (PD).col | `D905C94B` | 9494 | `55 AA` | 80 | **PASS** | — |
| 192 | ColecoVision/Public Domain/Killer Instinct by Daniel Bienvenu (1997) (PD).col | `58F10C63` | 9494 | `55 AA` | 80 | **PASS** | — |
| 193 | ColecoVision/Public Domain/Music Vol 1 by Daniel Bienvenu (2000) (PD).col | `0F3D9216` | 5888 | `55 AA` | 80 | **PASS** | — |
| 194 | ColecoVision/Public Domain/Nim by Daniel Bienvenu (Nov 03) (2000) (PD) [b1].col | `9B8F6DAD` | 6934 | `55 AA` | 0 | **FAIL** | Truncated bad dump (`[b1]`, 6934 B) |
| 195 | ColecoVision/Public Domain/Nim by Daniel Bienvenu (Nov 03) (2000) (PD).col | `9C059A51` | 6912 | `55 AA` | 80 | **PASS** | — |
| 196 | ColecoVision/Public Domain/Pere Noel by Daniel Bienvenu (2000) (PD).col | `3F84CC6C` | 14464 | `55 AA` | 80 | **PASS** | — |
| 197 | ColecoVision/Public Domain/Puckman Sounds V001 (2003) (PD).col | `CFD41A7A` | 32768 | `55 AA` | 80 | **PASS** | — |
| 198 | ColecoVision/Public Domain/Puckman Sounds V002 (2003) (PD).col | `913BB176` | 32768 | `55 AA` | 80 | **PASS** | — |
| 199 | ColecoVision/Public Domain/Puckman Sounds V003 (2003) (PD).col | `A7B81956` | 32768 | `55 AA` | 80 | **PASS** | — |
| 200 | ColecoVision/Public Domain/Purple Dinosaur Massacre by John Dondzila (1996) (PD).col | `137D6C4C` | 9494 | `55 AA` | 160 | **PASS** | — |
| 201 | ColecoVision/Public Domain/Reversi Demo by Daniel Bienvenu (2001) (PD).col | `BBEF9E8F` | 16512 | `55 AA` | 80 | **PASS** | — |
| 202 | ColecoVision/Public Domain/Sound FX Vol 1 by Daniel Bienvenu (2000) (PD).col | `0B619934` | 4608 | `55 AA` | 80 | **PASS** | — |
| 203 | ColecoVision/Public Domain/Sound FX Vol 2 by Daniel Bienvenu (2000) (PD).col | `040E3A9C` | 6912 | `55 AA` | 80 | **PASS** | — |
| 204 | ColecoVision/Public Domain/Space Invaders Collection Pack Demo (2002) (PD).col | `5191BBA9` | 16384 | `55 AA` | 480 | **PASS** | — |
| 205 | ColecoVision/Public Domain/Space Invasion Demo by John Dondzila (Feb 06) (1998) (PD).col | `1328D5C4` | 11292 | `55 AA` | 320 | **PASS** | — |
| 206 | ColecoVision/Public Domain/Space Invasion by John Dondzila (1998) (PD).col | `AF9B178C` | 16384 | `55 AA` | 80 | **PASS** | — |
| 207 | ColecoVision/Public Domain/Spectank Demo by Daniel Bienvenu (2000) (PD).col | `D5B4C25F` | 8704 | `55 AA` | 80 | **PASS** | — |
| 208 | ColecoVision/Public Domain/St-Valentine's Day (2002) (PD).col | `83EC4F49` | 13440 | `55 AA` | 80 | **PASS** | — |
| 209 | ColecoVision/Public Domain/St-Valentine's Day (No Alien Head) (2002) (PD).col | `52961076` | 9216 | `55 AA` | 80 | **PASS** | — |
| 210 | ColecoVision/Public Domain/Star Fortress by John Dondzila (1997) (PD).col | `F7F18E6F` | 16384 | `55 AA` | 80 | **PASS** | — |
| 211 | ColecoVision/Public Domain/Stubby Demo by Yannick Proulx (2001) (PD) [a1].col | `2F9DEBF9` | 8192 | `AA 55` | 800 | **PASS** | — |
| 212 | ColecoVision/Public Domain/Stubby Demo by Yannick Proulx (2001) (PD).col | `26C348DF` | 5440 | `55 AA` | 120 | **PASS** | — |
| 213 | ColecoVision/Public Domain/Superpong Demo (2000) (PD).col | `038D4E15` | 4480 | `55 AA` | 80 | **PASS** | — |
| 214 | ColecoVision/Public Domain/Tenchi Muyo Demo by Daniel Bienvenu (2000) (PD).col | `2F2DF2AC` | 16896 | `55 AA` | 80 | **PASS** | — |
| 215 | ColecoVision/Public Domain/Tic Tac Toe by Norman Nithman (1996) (PD) [a1].col | `969D77C8` | 3220 | `55 AA` | 80 | **PASS** | — |
| 216 | ColecoVision/Public Domain/Tic Tac Toe by Norman Nithman (1996) (PD).col | `9F22CD12` | 3233 | `55 AA` | 80 | **PASS** | — |
| 217 | ColecoVision/Public Domain/Winky Trap by John Dondzila (1997) (PD).col | `EAA5F606` | 16384 | `AA 55` | 800 | **PASS** | — |
| 218 | ColecoVision/Q-bert (1983) (Parker Bros)/ELDCDBPAPP (Q-bert Hack).col | `D3BD33E3` | 8192 | `55 AA` | 80 | **PASS** | — |
| 219 | ColecoVision/Q-bert (1983) (Parker Bros)/Q-bert (1983) (Parker Bros) [a1].col | `13F06ADC` | 8192 | `55 AA` | 80 | **PASS** | — |
| 220 | ColecoVision/Q-bert (1983) (Parker Bros)/Q-bert (1983) (Parker Bros).col | `532F61BA` | 8192 | `55 AA` | 80 | **PASS** | — |
| 221 | ColecoVision/Q-bert II (1984) (Parker Bros).col | `E45496D3` | 16384 | `55 AA` | 80 | **PASS** | — |
| 222 | ColecoVision/Quest for Quintana Roo (1983) (Sunrise)/Quest for Quintana Roo (1983) (Sunrise) [!].col | `2D32B1F0` | 16384 | `55 AA` | 80 | **PASS** | — |
| 223 | ColecoVision/Quest for Quintana Roo (1983) (Sunrise)/Quest for Quintana Roo (1983) (Sunrise) [a1].col | `EEC81C42` | 16384 | `55 AA` | 80 | **PASS** | — |
| 224 | ColecoVision/River Raid (1982-84) (Activision) [!].col | `FE897F9C` | 16384 | `55 AA` | 80 | **PASS** | — |
| 225 | ColecoVision/Robin Hood (1984) (Xonox)/Robin Hood (1984) (Xonox) [a1].col | `0EB45D6E` | 16384 | `55 AA` | 160 | **PASS** | — |
| 226 | ColecoVision/Robin Hood (1984) (Xonox)/Robin Hood (1984) (Xonox).col | `CDB8D3CF` | 16384 | `55 AA` | 160 | **PASS** | — |
| 227 | ColecoVision/Roc 'N Rope (1983-84) (Konami).col | `3CACA004` | 24576 | `AA 55` | 800 | **PASS** | — |
| 228 | ColecoVision/Rock 'N' Bolt (1984) (Telegames)/Rock 'N' Bolt (1984) (Telegames) [a1].col | `AF49A0C3` | 16384 | `55 AA` | 200 | **PASS** | — |
| 229 | ColecoVision/Rock 'N' Bolt (1984) (Telegames)/Rock 'N' Bolt (1984) (Telegames).col | `522B59B9` | 16384 | `55 AA` | 200 | **PASS** | — |
| 230 | ColecoVision/Rocky Super-Action Boxing (1983) (Coleco).col | `046F4B70` | 24576 | `AA 55` | 800 | **PASS** | — |
| 231 | ColecoVision/Rolloverture (1983) (Sunrise).col | `E4585C0A` | 16384 | `55 AA` | 80 | **PASS** | — |
| 232 | ColecoVision/Sammy Lightfoot (1983) (Sierravision)/Sammy Lightfoot (1983) (Sierravision) [a1].col | `3563286B` | 16384 | `55 AA` | 160 | **PASS** | — |
| 233 | ColecoVision/Sammy Lightfoot (1983) (Sierravision)/Sammy Lightfoot (1983) (Sierravision).col | `C5F69A1B` | 16384 | `55 AA` | 160 | **PASS** | — |
| 234 | ColecoVision/Sector Alpha (1983) (Spectravideo)/Sector Alpha (1983) (Spectravideo) [a1].col | `8A46E5FA` | 24576 | `55 AA` | 240 | **PASS** | — |
| 235 | ColecoVision/Sector Alpha (1983) (Spectravideo)/Sector Alpha (1983) (Spectravideo) [a2].col | `BA14A83A` | 32768 | `55 AA` | 240 | **PASS** | — |
| 236 | ColecoVision/Sector Alpha (1983) (Spectravideo)/Sector Alpha (1983) (Spectravideo).col | `FE5F4602` | 32768 | `55 AA` | 240 | **PASS** | — |
| 237 | ColecoVision/Sewer Sam (1984) (Interphase).col | `74057241` | 24576 | `55 AA` | 80 | **PASS** | — |
| 238 | ColecoVision/Sir Lancelot (1983) (Xonox) [!].col | `DD76775D` | 16384 | `55 AA` | 80 | **PASS** | — |
| 239 | ColecoVision/Skiing (1986) (Telegames).col | `B37D48BD` | 8192 | `55 AA` | 80 | **PASS** | — |
| 240 | ColecoVision/Slither (1983) (Century II)/Slither (1983) (Century II) [o1].col | `5CDB00D3` | 24576 | `AA 55` | 800 | **PASS** | — |
| 241 | ColecoVision/Slither (1983) (Century II)/Slither (1983) (Century II).col | `53D2651C` | 16384 | `AA 55` | 800 | **PASS** | — |
| 242 | ColecoVision/Slurpy (1984) (Xonox)/Slurpy (1984) (Xonox) [b1].col | `8871E9FD` | 16384 | `55 AA` | 160 | **PASS** | — |
| 243 | ColecoVision/Slurpy (1984) (Xonox)/Slurpy (1984) (Xonox).col | `27F5C0AD` | 24576 | `55 AA` | 160 | **PASS** | — |
| 244 | ColecoVision/Smurf - Paint 'n Play Workshop (1983).col | `97C0382D` | 24576 | `AA 55` | 800 | **PASS** | — |
| 245 | ColecoVision/Smurf - Rescue in Gargamel's Castle (1982)/Smurf - Rescue in Gargamel's Castle (1982) [b1].col | `D1A1FE0B` | 16384 | `AA 55` | 800 | **PASS** | — |
| 246 | ColecoVision/Smurf - Rescue in Gargamel's Castle (1982)/Smurf - Rescue in Gargamel's Castle (1982).col | `42850379` | 16384 | `AA 55` | 800 | **PASS** | — |
| 247 | ColecoVision/Space Fury (1983) (Sega)/Space Fury (1983) (Sega) [b1].col | `567BE2B0` | 16384 | `AA 55` | 800 | **PASS** | — |
| 248 | ColecoVision/Space Fury (1983) (Sega)/Space Fury (1983) (Sega).col | `DF8DE30F` | 16384 | `AA 55` | 800 | **PASS** | — |
| 249 | ColecoVision/Space Panic (1983) (Universal).col | `5BDF2997` | 16384 | `AA 55` | 800 | **PASS** | — |
| 250 | ColecoVision/Spectron (1983) (Spectravideo).col | `3564E134` | 16384 | `55 AA` | 240 | **PASS** | — |
| 251 | ColecoVision/Spy Hunter (1983-84) (Midway)/Spy Hunter (1983-84) (Midway) [b1].col | `0B8DB61E` | 32768 | `AA 55` | 800 | **PASS** | — |
| 252 | ColecoVision/Spy Hunter (1983-84) (Midway)/Spy Hunter (1983-84) (Midway).col | `36478923` | 32768 | `AA 55` | 800 | **PASS** | — |
| 253 | ColecoVision/Squish 'Em Sam! (1983) (Interphase).col | `6C82E0CC` | 16384 | `55 AA` | 80 | **PASS** | — |
| 254 | ColecoVision/Star Trek - Strategic Operations Simulator (1984) (Sega)/Star Trek - Strategic Operations Simulator (1984) (Sega).col | `AFF42AA9` | 32768 | `AA 55` | 800 | **PASS** | — |
| 255 | ColecoVision/Star Trek - Strategic Operations Simulator (1984) (Sega)/Star Trek - Strategic Operations Simulator (1984) (Sega)[b1].col | `B8EA7B19` | 24574 | `AA 55` | 800 | **PASS** | — |
| 256 | ColecoVision/Star Wars - The Arcade Game (1984) (Parker Bros).col | `0E75B3BF` | 16384 | `55 AA` | 80 | **PASS** | — |
| 257 | ColecoVision/Steamroller (1984) (Activision) (Prototype).col | `153AC4EF` | 16384 | `55 AA` | 80 | **PASS** | — |
| 258 | ColecoVision/Strike It! (1983) (Telegames)/Strike It! (1983) (Telegames) [!].col | `1D9082FB` | 10240 | `AA 55` | 800 | **PASS** | — |
| 259 | ColecoVision/Strike It! (1983) (Telegames)/Strike It! (1983) (Telegames) [b1].col | `D247A1C8` | 16384 | `AA 55` | 800 | **PASS** | — |
| 260 | ColecoVision/Subroc (1983) (Sega)/Subroc (1983) (Sega) [a1].col | `2ECC2C3B` | 32768 | `AA 55` | 800 | **PASS** | — |
| 261 | ColecoVision/Subroc (1983) (Sega)/Subroc (1983) (Sega).col | `509267F8` | 24576 | `AA 55` | 800 | **PASS** | — |
| 262 | ColecoVision/Super Action Baseball (1983) (Coleco)/Super Action Baseball (1983) (Coleco) [a1].col | `E1B8EB25` | 21504 | `AA 55` | 800 | **PASS** | — |
| 263 | ColecoVision/Super Action Baseball (1983) (Coleco)/Super Action Baseball (1983) (Coleco).col | `97217677` | 24576 | `AA 55` | 800 | **PASS** | — |
| 264 | ColecoVision/Super Action Controller Test Cartridge (1983) (Nuvatec).col | `EB6CB4D8` | 16384 | `AA 55` | 800 | **FAIL** | Hardware tester; waits on VBlank NMI (`PC=0x81A8`) |
| 265 | ColecoVision/Super Action Football (1984) (Coleco)/Super Action Football (1984) (Coleco) [a1].col | `B00EFD22` | 32768 | `AA 55` | 800 | **PASS** | — |
| 266 | ColecoVision/Super Action Football (1984) (Coleco)/Super Action Football (1984) (Coleco).col | `62619DC0` | 32768 | `AA 55` | 800 | **PASS** | — |
| 267 | ColecoVision/Super Action Soccer (1984) (Coleco).col | `ACAC69DD` | 32768 | `AA 55` | 800 | **PASS** | — |
| 268 | ColecoVision/Super Cobra (1983) (Parker Bros)/Super Cobra (1983) (Parker Bros) [a1].col | `F84622D2` | 8192 | `55 AA` | 480 | **PASS** | — |
| 269 | ColecoVision/Super Cobra (1983) (Parker Bros)/Super Cobra (1983) (Parker Bros).col | `6CB5CB8F` | 8192 | `55 AA` | 480 | **PASS** | — |
| 270 | ColecoVision/Super Cross Force (1983) (Spectravideo)/Super Cross Force (1983) (Spectravideo) [a1].col | `6C4ED807` | 16384 | `55 AA` | 240 | **PASS** | — |
| 271 | ColecoVision/Super Cross Force (1983) (Spectravideo)/Super Cross Force (1983) (Spectravideo).col | `8093B672` | 16384 | `55 AA` | 240 | **PASS** | — |
| 272 | ColecoVision/Super DK! (1983) (Prototype).col | `EF25AF90` | 32768 | `AA 55` | 800 | **PASS** | — |
| 273 | ColecoVision/Super DK! Junior (1983) (Prototype).col | `C2E7F0E0` | 32768 | `AA 55` | 800 | **PASS** | — |
| 274 | ColecoVision/Tank Wars (1983) (Bit Corp) [!].col | `7F0BAA89` | 12288 | `AA 55` | 960 | **PASS** | — |
| 275 | ColecoVision/Tapper (1984) (Midway)/Tapper (1984) (Midway) [b1].col | `6EAB5D44` | 32768 | `AA 55` | 800 | **PASS** | — |
| 276 | ColecoVision/Tapper (1984) (Midway)/Tapper (1984) (Midway).col | `8AFD7DB2` | 32768 | `AA 55` | 800 | **PASS** | — |
| 277 | ColecoVision/Tarzan (1984) (Coleco).col | `EFF35A70` | 24576 | `AA 55` | 800 | **PASS** | — |
| 278 | ColecoVision/Telly Turtle (1984) (Carousel).col | `C8BC1950` | 16384 | `AA 55` | 800 | **PASS** | — |
| 279 | ColecoVision/Threshold (1983) (Sierravision).col | `1593F7DF` | 16384 | `55 AA` | 360 | **PASS** | — |
| 280 | ColecoVision/Time Pilot (1983) (Konami).col | `B3A1EACB` | 16384 | `AA 55` | 800 | **PASS** | — |
| 281 | ColecoVision/Tomarc the Barbarian (1984) (Xonox)/Tomarc the Barbarian (1984) (Xonox) [b1].col | `3FA0CDCB` | 16384 | `55 AA` | 80 | **PASS** | — |
| 282 | ColecoVision/Tomarc the Barbarian (1984) (Xonox)/Tomarc the Barbarian (1984) (Xonox).col | `1E14397E` | 16384 | `55 AA` | 80 | **PASS** | — |
| 283 | ColecoVision/Tournament Tennis (1984) (Imagic) [!].col | `C1D5A702` | 16384 | `AA 55` | 800 | **PASS** | — |
| 284 | ColecoVision/Tunnels & Trolls Demo (1983) (Adam).col | `4DEFCDFA` | 21504 | `55 AA` | 360 | **PASS** | — |
| 285 | ColecoVision/Turbo (1982) (Sega).col | `6CA80B63` | 16384 | `AA 55` | 800 | **PASS** | — |
| 286 | ColecoVision/Tutankham (1983) (Parker Bros)/Tutankham (1983) (Parker Bros) [o1].col | `10CC33A3` | 16384 | `55 AA` | 80 | **PASS** | — |
| 287 | ColecoVision/Tutankham (1983) (Parker Bros)/Tutankham (1983) (Parker Bros).col | `0408F58C` | 12288 | `55 AA` | 80 | **PASS** | — |
| 288 | ColecoVision/Up 'N Down (1984) (Sega).col | `FDD52CA0` | 16384 | `55 AA` | 80 | **PASS** | — |
| 289 | ColecoVision/Venture (1982) (Exidy)/Vampire (Venture Hack).col | `3DA70B52` | 16384 | `AA 55` | 800 | **PASS** | — |
| 290 | ColecoVision/Venture (1982) (Exidy)/Venture (1982) (Exidy).col | `8E5A4AA3` | 16384 | `AA 55` | 800 | **PASS** | — |
| 291 | ColecoVision/Venture (1982) (Exidy)/Venture (1982) [b1].col | `1D7EB7D1` | 16384 | `AA 55` | 800 | **PASS** | — |
| 292 | ColecoVision/Victory (1983).col | `5F20BF49` | 24576 | `AA 55` | 800 | **PASS** | — |
| 293 | ColecoVision/Video Hustler (1984) (Konami) (Prototype).col | `A9177B20` | 8192 | `AA 55` | 800 | **PASS** | — |
| 294 | ColecoVision/War Games (1983-84).col | `6E0150C1` | 24576 | `AA 55` | 920 | **PASS** | — |
| 295 | ColecoVision/War Room (1983) (Probe 2000)/War Room (1983) (Probe 2000) [a1].col | `261B7D56` | 24576 | `55 AA` | 120 | **PASS** | — |
| 296 | ColecoVision/War Room (1983) (Probe 2000)/War Room (1983) (Probe 2000).col | `308A949B` | 32768 | `55 AA` | 120 | **PASS** | — |
| 297 | ColecoVision/Wing War (1983) (Imagic).col | `04EEEF44` | 16384 | `AA 55` | 800 | **PASS** | — |
| 298 | ColecoVision/Wizard of Id's Wizmath (1984) (Sierravision).col | `B9BA2BB6` | 16384 | `55 AA` | 280 | **PASS** | — |
| 299 | ColecoVision/Word Feud (1984) (Xonox).col | `9F49BED8` | 16384 | `55 AA` | 80 | **PASS** | — |
| 300 | ColecoVision/Yolk's on You, The (1983) (20th Century Fox) (Prototype).col | `997AD8DE` | 16384 | `55 AA` | 80 | **PASS** | — |
| 301 | ColecoVision/Zaxxon (1982) (Sega)/Zaxxon (1982) (Sega) [b1].col | `1F947468` | 24576 | `AA 55` | 800 | **PASS** | — |
| 302 | ColecoVision/Zaxxon (1982) (Sega)/Zaxxon (1982) (Sega).col | `8CB0891A` | 24576 | `AA 55` | 800 | **PASS** | — |
| 303 | ColecoVision/Zenji (1984) (Activision).col | `6E523E50` | 16384 | `55 AA` | 440 | **PASS** | — |
