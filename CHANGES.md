# Changes

The dated history of MEDIAtoVIRCON, newest first.

The version string (`MEDIAtoVIRCON --version`, `VERSION` in `inc/MEDIAtoVIRCON.h`) is `20261207-release`; `make version VERSION=YYYYMMDD-status` stamps it everywhere it is written.

## 20261207-release

The first release. The converter itself is the one described under `20261205-dev` below; what this entry adds is the release tooling.

- **Release workflow** (`.github/workflows/release-builds.yml`, "Generate Global Binaries", run by hand with `build_type` `test` or `release`), built like v32cc's:
  - a version job reads `VERSION` from `inc/MEDIAtoVIRCON.h` and checks that `make version` stamped it into the man pages (English, Spanish, French), the three READMEs and this file (a warning on a test run, an error on a release run), and that the release text exists;
  - a check job builds with warnings as errors, runs `make test` and `make mancheck`, and builds with CMake and runs `ctest`, before the platform jobs start;
  - one zip per platform: Windows (x86_64; arm64 when its optional job succeeds), macOS (x86_64, arm64), Linux (x86_64, arm64, and armv7 / armv8 for the Raspberry Pi), and, as optional jobs, OpenBSD (x86_64, arm64) and Haiku (x86_64). Each is built on its own platform, run through `make test`, packed with `make dist`, then unpacked and tested again (`tests/package_test.sh`, and `tests/run_tests.sh` against the packaged program);
  - a `release` run makes the GitHub release `v<VERSION>` from `.github/release-notes.md`, with `SHA256SUMS.txt`: a draft unless `publish_release` is ticked, a pre-release for a `-dev` version, and it refuses to go ahead when a required platform's zip is missing.
- **CI** (`.github/workflows/ci.yml`, replacing `tests.yml`): Linux with warnings as errors (gcc and clang), CMake, macOS, Windows (MSYS2 UCRT64) and OpenBSD, on every push and pull request; the OpenBSD job may fail without failing the run.
- **`make dist`** packs the built program, the format-named aliases (symbolic links; copies on Windows), the READMEs, `CHANGES.md`, the man pages and `LICENSE` into `MEDIAtoVIRCON-<version>-<os>-<arch>.zip`, laid out for unpacking into the `v32tools` folder. The FFmpeg libraries are not in it.
- **`make version`** now also stamps the version line of the three READMEs and of this file; the READMEs say what `--version` prints.
- **Windows detection** in the Makefile also looks at `OS=Windows_NT` and at the MSYS2 CLANG and UCRT names of `uname -s`, so the program is `MEDIAtoVIRCON.exe` in every MSYS2 environment.
- The release workflow no longer builds the `.tar.gz` and `.deb` packages that `cpack` wrote; the CPack settings in `CMakeLists.txt` are unchanged.

## 20261205-dev

First version: images to VTEX and sounds to VSND, both read with FFmpeg;
autodetection, `-f` and `--<fmt>` options, `<FMT>toVTEX` / `<FMT>toVSND` program names, resizing,
frame selection, sample-rate control, `--bios` limit, `M4AtoVSND` and other named aliases; Makefile and CMake builds; man pages and
READMEs in English, Spanish and French.
