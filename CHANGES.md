# Changes

The dated history of MEDIAtoVIRCON, newest first.

The version string (`MEDIAtoVIRCON --version`, `VERSION` in `inc/MEDIAtoVIRCON.h`) is `20270101-release`; `make version VERSION=YYYYMMDD-status` stamps it everywhere it is written.

## 20270101-release: release zips

- **`make release-build`** makes this system's release zip in `build/dist`, from a copy of the sources, and tries it out; **`make release-upload`** puts it
  into the release on GitHub with its checksum. Scripts: `scripts/release-build.sh`, `scripts/release-upload.sh`.
- `make archive` copies this version's release zips from `build/dist` to `../` before it cleans.
- Release workflow: the macOS zips are optional. They are made by a job of its own (`make release-build`) that the release does not wait for, and join the
  release when GitHub had a Mac; `with_macos` turns it off. When something else fails, the release is still made, as a draft whose text says what is missing.
- The macOS tests on every push are in a workflow of their own, `ci-macos.yml`.
- Release workflow: a push that changes the workflow while a release is being built no longer makes its last step fail (403).
- Release workflow: the Haiku zip is made on R1/beta6. Haiku took the packages of R1/beta5 off its servers, so nothing could be installed there any more.

## 20261229-dev: the v32 compilers take .vmap files

- The tile map directives of the v32 compilers and of v32as take a `.vmap` now, with its width in tiles; the READMEs
  (English, Spanish, French) say so. The function that knows a `.vmap` by its name is the one in `src/tmx.c`, the reader the
  v32 tools share; `src/map.c` had its own copy. No change to the program; `make test` 147 passed, `make mancheck` ok.

## 20261227-dev: release check

- Docs: the READMEs (English, Spanish, French) say that on Windows `-DM2V_INSTALL_DLLS=ON` has `cmake --install` put the DLLs
  MEDIAtoVIRCON loads beside it (CMake 3.21 or later), for the CMake change of the Windows build. No change to the program;
  `make test` 147 passed, `make mancheck` ok.

## 20261226-dev: tempo changes of MIDI files

- **MIDI import keeps tempo changes.** The first tempo of a file was used for the whole song. Now each line of the song has `t` commands at the places where
  the file changes, on the grid and in whole BPM; a note or rest that goes on over a change is tied (`c4& t60 c4`). Before the first tempo of a file it is
  120 BPM, as the MIDI standard says. A file with one tempo gives the same text as before. `src/v32synth.c`, the copy shared by the v32 tools (v32lua
  20261226-dev). Test in `tests/run_tests.sh`.

## 20261225-dev: V32SYNTH without clicks, a better MIDI import

- **Fix: MIDI import kept too few instruments.** Lines were handed out in the order the notes came, so a busy file lost half
  its notes and whole parts were heard only here and there. Now every MIDI channel has a line of its own while there are enough (drums and
  a bass first), and inner notes of chords are what is left out. A tune that a file holds twice (channels 1 to 10 and 13 to 16, as made for
  Windows 3.x) is imported once. New: 26 starting instruments instead of 9, of which only those used are written; channel volume, expression
  and pedal; programs set in another track; notes held to the end of a track. Comments count the notes kept of each channel. A damaged
  file could make the reader write outside its tables. Tests in `tests/run_tests.sh`.
- **Fix: the renderer follows the new V32SYNTH player** (`src/v32synth.c`), so a `.tone` or MIDI file played into `.wav`, `.vsnd` or `.mp3` still sounds exactly like the cartridge. A note that began while another sounded, a note that ended in the middle of its wave, and a large step of a short envelope made the sound jump, which was heard as crackling (HULLABAHUE's music). The player now starts a note, and moves a voice whose volume takes a large step, where its wave is as high as what was heard last, and lets a finished note run to the end of its wave. For `sine`, `triangle`, `nestri` and the soft waves; `saw`, the pulses and the noises are made of jumps and play as before.
- Tests: a sine with notes over notes in `tests/run_tests.sh`.

## 20261224-dev: Tiled maps (.tmx) to .vmap

- **`.tmx` input** (`src/map.c`): a map drawn in Tiled gives one `LAYER.vmap` per tile layer, 32-bit little-endian words with no header, the files `tiled2vircon` writes; `MEDIAtoVIRCON map.tmx -o folder` takes the same arguments. Without `-o` they go beside the map; `-o name.vmap` writes one layer.
- **`--layer <name>`**: the only layer to convert.
- **Alias** `TMXtoVMAP`, installed and packaged.
- Read by `src/tmx.c` (`inc/tmx.h`), the reader shared by the v32 tools: CSV, Base64 (plain, zlib, gzip) and XML layer data, layers in groups. FFmpeg takes no part.
- Tests: map conversions and errors in `tests/run_tests.sh`.

## 20261221-dev: MP3 output, TONEtoWAV and TONEtoMP3

- **MP3 from music** (`src/mp3.c`): a `.tone` or MIDI file can be played into an `.mp3` (`-o song.mp3`, `--to mp3`, or the name `TONEtoMP3` / `MIDtoMP3`), through FFmpeg's MP3 encoder (libmp3lame at quality 2, or another at 192 kbit/s).
- **`--fade <seconds>`** (0 to 60): after the passes of a looping song, go on into the loop and fade out. Default: 8 for MP3, 0 for `.wav` and `.vsnd`.
- **`--peak <dB>|off`** (-60 to 0 dBFS): bring the loudest sample to that level. Default: -1 for MP3, off for `.wav` and `.vsnd`.
- **`--title <text>`**: the title tag of an MP3 (default: the song's name).
- **Aliases** `TONEtoWAV` and `TONEtoMP3` are now installed and packaged.
- Without the new options, `.wav` and `.vsnd` output is unchanged.
- Tests: MP3, fade and peak checks; the MP3 ones are skipped where FFmpeg has no MP3 encoder.

## 20261219-dev: eight soft waves in V32SYNTH

- **V32SYNTH**: `wave=epiano`, `organ`, `strings`, `reed`, `flute`, `brass`, `marimba` and `choir`, mellower than `saw` and the pulses. They follow the old waves in the list, so every existing `.tone` file gives the same data. The same `v32synth.c` and `v32synth.h` as in v32lua 20261219-dev.

- **Docs: Spanish and French man pages in line with the English**: `-f format, --format format`, the DESCRIPTION sentences on FFmpeg and the 268435456-sample limit, and smaller fixes (`-s` "W by H", `--fit`, `--bios`, FORMAT NAMES). The READMEs already matched.

## 20261217-dev: MIDI and V32SYNTH tone files

- **Fix (2026-12-18, V32SYNTH core)**: a bracket ends an instrument's name; `[c @maj]2 d` and `@maj[c]2` were written out as `@majd` and `@majc` and refused. The same `src/v32synth.c` as in v32lua 20261218-dev.
- **MIDI to V32SYNTH** (`src/tone.c`): a Standard MIDI File (`.mid`, `.midi`; known by its `MThd` header) becomes a V32SYNTH tone file, `.tone`, for the V32SYNTH player of v32lua, v32cc, v32c++, V32BASIC and v32as. `--grid` (1 to 64, default 16) sets the note grid and `--voices` (1 to 8, default 8) the most notes at once. This is the conversion of v32lua's `v32tone midi`, so a project no longer needs that tool for it.
- **Tone files to sounds**: a `.tone` file (or a MIDI file) is played through the V32SYNTH voice model into a `.vsnd` or a `.wav`, the same bytes as `v32tone bake` and `v32tone render`. `--song` picks the song or sound effect (default: the first song), `--loops` the passes of a looping song (1 to 100, default 1); `--bios` applies. A warning says when the mix is loud enough to clip.
- **`-t, --to tone|vsnd|wav`** says what a music input becomes; otherwise the extension of `-o` does, else `.tone` from MIDI and `.vsnd` from `.tone`.
- **Aliases** `MIDtoTONE`, `MIDtoVSND` and `TONEtoVSND` are installed (`TONEtoWAV` and the rest work under any name of that shape). `--list-formats` and `--identify` call the new kind `music`.
- The V32SYNTH core (`src/v32synth.c`, `inc/v32synth.h`) is the same file as in the compilers; it gained `v32s_midi_data_to_tone`, which reads a MIDI file already in memory, so names in UTF-8 work on Windows too. The music paths use neither FFmpeg nor any other library.
- Tests: 30 music checks in `tests/run_tests.sh`, written byte by byte like the rest.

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
