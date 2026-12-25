# v0.1 validation

Recorded release validation: December 20, 2026.

| Check | Result |
| :--- | :--- |
| Linux CMake Release desktop build | PASS |
| Desktop-linked core unit checks | 73/73 PASS |
| Linux CMake headless build | PASS |
| Headless-linked core unit checks | 73/73 PASS |
| Linux Makefile build and unit checks | PASS (73/73) |
| Installed executable `--help` | PASS |
| Compatibility register row/count reconciliation | 303 rows: 296 PASS, 4 WARN, 3 FAIL |
| ROM/BIOS replay | Not run: media and original sweep runner absent |
| Interactive desktop/gamepad/audio verification | Not run |
| Windows build | Not run; desktop uses POSIX dynamic loading |
| GitHub Actions | Configured, not executed remotely |

The original compatibility report is retained as historical evidence, not a fresh ROM test. The unit suite is not an independent physical hardware accuracy benchmark. The desktop compiler reports existing misleading-indentation warnings in UI headers. No emulation core source was changed during release preparation.
