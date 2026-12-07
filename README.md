# MEDIAtoVIRCON

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md)

All-in-one media converter for the [Vircon32](https://www.vircon32.com) fantasy console: images become textures (`.vtex`), sounds become sounds (`.vsnd`). A community companion to the stock `png2vircon` and `wav2vircon`.

`MEDIAtoVIRCON --version` prints `20261207-release`. The version is defined once, as `VERSION` in `inc/MEDIAtoVIRCON.h`; `make version VERSION=...` stamps it into the man pages, the READMEs and `CHANGES.md`.

## Requirements

| System | Packages |
|---|---|
| Debian / Ubuntu | `sudo apt install build-essential pkg-config libavformat-dev libavcodec-dev libswscale-dev libswresample-dev libavutil-dev` |
| Fedora | `sudo dnf install gcc make pkgconf ffmpeg-free-devel` |
| macOS (Homebrew) | `brew install pkgconf ffmpeg` |
| Windows (MSYS2 UCRT64) | `pacman -S make mingw-w64-ucrt-x86_64-{gcc,cmake,pkgconf,ffmpeg}` |
| FreeBSD | `pkg install gmake pkgconf ffmpeg` |
| OpenBSD | `pkg_add gmake ffmpeg` |
| Haiku | `pkgman install ffmpeg6_devel pkgconfig` |

A C compiler, pkg-config, FFmpeg 5.1 or later.

## Building

```sh
make                      # bin/MEDIAtoVIRCON   (BSD: gmake)
make test
make install              # ~/bin;  make sysinstall -> /usr/local
```

CMake:

```sh
cmake -S . -B build-cmake            # MSYS2: -G "MSYS Makefiles"
cmake --build build-cmake
ctest --test-dir build-cmake
cmake --install build-cmake
```

## Usage

```sh
MEDIAtoVIRCON ship.png music.mp3       # ship.vtex, music.vsnd
MEDIAtoVIRCON -o title.vtex --fit photo.jpg
MEDIAtoVIRCON -s 64x64 --filter point sprite.bmp
MEDIAtoVIRCON --frame 3 walk.gif
MEDIAtoVIRCON -f tga picture.dat       # read as TGA
MEDIAtoVIRCON --identify *
JPEGtoVTEX photo.jpg                    # format taken from the program name
```

| Option | Meaning |
|---|---|
| `-o <file>` | output file (single input only) |
| `-f, --format <fmt>; --png, --wav, ...` | input format instead of autodetection (`-f auto` detects) |
| `--list-formats, --identify` | list formats; only report what each input is |
| `-s <W>x<H>` | resize an image |
| `--fit` | shrink anything over 1024x1024, keeping proportions |
| `--filter lanczos\|point` | resizing filter (default lanczos) |
| `--frame <n>` | frame of a multi-image file, from 0 |
| `--bios` | enforce the BIOS sound limit (1048576 samples) |
| `-r <rate>` | output sample rate (default 44100; 0 keeps the input's) |
| `-v, -h, --version` | verbose, help, versions |

## Input formats

Images: PNG, JPEG, GIF, BMP, TIFF, WebP, TGA, Netpbm, PCX, ICO, XPM.
Sounds: WAV, MP3, Ogg (Vorbis/Opus/FLAC), FLAC, AIFF, AU, M4A/MP4, AAC, WMA, VOC.
What can actually be decoded depends on how your FFmpeg was built. Detection goes by content first, then extension.

## Format-named aliases

Installed as symlinks (copies on Windows): `PNGtoVTEX`, `JPGtoVTEX`, `JPEGtoVTEX`, `GIFtoVTEX`, `BMPtoVTEX`, `TGAtoVTEX`, `WAVtoVSND`, `MP3toVSND`, `OGGtoVSND`, `FLACtoVSND` and `M4AtoVSND`. Any `<FMT>toVTEX` (image) or `<FMT>toVSND` (sound) name works, in any letter case, and fixes the input format; `-f` overrides it. None of these collide with the stock tool names.

## Compared with the stock converters

`-o`, `-r`, `-v` and `--version` work as they do there. On the stock test files and a set of PNG and 44100 Hz WAV variants the output is byte-for-byte the same. When the sample rate has to change, FFmpeg's resampler is used, so samples differ slightly from the stock (SDL) result.

## Limits and notes

- Textures are at most 1024x1024; sounds hold 1 to 268435456 samples (the limit for all the sounds of a cartridge together). A cartridge also takes at most 256 textures and 1024 sounds, and this converter, working file by file, does not check those totals. BIOS sounds are at most 1048576 samples: use `--bios` to enforce that.
- 16-bit images keep the high byte of each sample. JPEG and lossy WebP colours can differ slightly from other decoders.
- Animated WebP needs FFmpeg 9.0 or later.
- Output rates other than 44100 Hz are allowed but warned about.
- Windows: the program needs the FFmpeg DLLs, so run it from MSYS2 or put its `bin` directory on the `PATH`.
