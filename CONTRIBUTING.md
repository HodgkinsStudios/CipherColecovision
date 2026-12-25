# Contributing to CipherColecoVision

## Build and test

Build the project with `./build.sh` and run all registered tests before proposing a change. See [build and validation](docs/BUILD_AND_VALIDATION.md).

## Development standards

Prefer documented hardware behavior, reproducible diagnostics and targeted tests. Do not add game-specific core fixes to bypass an emulation defect. Separate verified behavior from assumptions and record hardware profile, region, mapper, ROM hash, reproduction steps and observed results when reporting a problem.

## Repository hygiene and licensing

Do not commit build products, private development checkpoints, ROMs, BIOS files, saved games or credentials. Preserve documented interfaces and third-party license notices. Contributions to the original project are offered under its [MIT License](LICENSE); preserve applicable third-party attribution and license terms.
