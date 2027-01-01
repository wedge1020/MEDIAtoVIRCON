# MEDIAtoVIRCON

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md)

All-in-one media converter for the [Vircon32](https://www.vircon32.com) fantasy console: images become textures (`.vtex`), sounds become sounds (`.vsnd`), and MIDI files become V32SYNTH tone files (`.tone`), which it can also play into sounds (`.vsnd`, `.wav`, `.mp3`); Tiled maps (`.tmx`) become tile map files (`.vmap`). A community companion to the stock `png2vircon`, `wav2vircon` and `tiled2vircon`.

`MEDIAtoVIRCON --version` prints `20270101-release`. The version is defined once, as `VERSION` in `inc/MEDIAtoVIRCON.h`; `make version VERSION=...` stamps it into the man pages, the READMEs and `CHANGES.md`.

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

A C compiler, pkg-config, FFmpeg 5.1 or later. The music conversions do not use FFmpeg, except to write MP3, which needs an FFmpeg with an MP3 encoder (usually libmp3lame).

## Building

```sh
make                      # bin/MEDIAtoVIRCON   (BSD: gmake)
make test
make install              # ~/bin;  make sysinstall -> /usr/local
```

**Release zips on your own computer.** `make release-build` makes this system's release zip, tests it and puts it in
`build/dist/`, as the release workflow does; `make release-upload` adds it to the release on GitHub, with its checksum
(it asks first, and needs `gh`). This is for when GitHub has no Mac free: the workflow's macOS zips are optional. On a
Mac, `MAC_ARCH=x86_64` or `arm64` makes the other kind; but Homebrew's libraries are of one kind, so make each zip on
its kind of Mac. `make archive` copies these zips to `../` too.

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
MEDIAtoVIRCON theme.mid                 # theme.tone (V32SYNTH)
MEDIAtoVIRCON -o theme.vsnd theme.tone  # the tone file played into a sound
TONEtoMP3 --song theme song.tone       # song.mp3, to listen to outside the game
MEDIAtoVIRCON -o maps level.tmx        # maps/LAYER.vmap for every tile layer
MEDIAtoVIRCON level.tmx                # the same, beside level.tmx
TMXtoVMAP --layer Walls -o walls.vmap level.tmx  # one layer
```

| Option | Meaning |
|---|---|
| `-o <file>` | output file (single input only); for maps, a folder or a `.vmap` file |
| `-f, --format <fmt>; --png, --wav, ...` | input format instead of autodetection (`-f auto` detects) |
| `--list-formats, --identify` | list formats; only report what each input is |
| `-s <W>x<H>` | resize an image |
| `--fit` | shrink anything over 1024x1024, keeping proportions |
| `--filter lanczos\|point` | resizing filter (default lanczos) |
| `--frame <n>` | frame of a multi-image file, from 0 |
| `--bios` | enforce the BIOS sound limit (1048576 samples) |
| `-r <rate>` | output sample rate (default 44100; 0 keeps the input's) |
| `-t, --to tone\|vsnd\|wav\|mp3` | what a music input becomes (default: the extension of `-o`, else `.tone` from MIDI and `.vsnd` from `.tone`) |
| `--grid <n>` | MIDI notes snap to 1/n notes: 1, 2, 4, 8, 16 (default), 32 or 64 |
| `--voices <n>` | most MIDI notes at once, 1 to 8 (default 8); the rest are dropped |
| `--song <name>` | song or sound effect of a `.tone` file to play into a sound (default: the first song) |
| `--loops <n>` | passes of a looping song in a sound, 1 to 100 (default 1) |
| `--fade <seconds>` | fade a looping song out over this much more of its loop, 0 to 60 (default: 8 for MP3, else 0) |
| `--peak <dB>\|off` | bring the loudest sample to this level, -60 to 0 dBFS (default: -1 for MP3, else off) |
| `--title <text>` | title tag of an MP3 (default: the song's name) |
| `--layer <name>` | the only layer of a map to convert |
| `-v, -h, --version` | verbose, help, versions |

## Input formats

Images: PNG, JPEG, GIF, BMP, TIFF, WebP, TGA, Netpbm, PCX, ICO, XPM.
Sounds: WAV, MP3, Ogg (Vorbis/Opus/FLAC), FLAC, AIFF, AU, M4A/MP4, AAC, WMA, VOC.
Music: Standard MIDI Files (`.mid`, `.midi`), V32SYNTH tone files (`.tone`).
Maps: Tiled maps (`.tmx`).
What can actually be decoded depends on how your FFmpeg was built (music excepted). Detection goes by content first, then extension; a `.tone` file is known by its extension.

## Music: MIDI and V32SYNTH

V32SYNTH is the tone synthesizer that v32lua, v32cc, v32c++, V32BASIC and v32as share: a `.tone` text file holds instruments and songs, the compiler puts small wave tables and note lists into the cartridge (`#tone`, `--#tone`, `'$TONE`, `%tone`), and a player in the game sounds them on the console's sound channels. A song costs a few kilobytes where the same music recorded as a `.vsnd` costs megabytes. The format is described in each compiler's `SYNTH.md`.

- **MIDI to `.tone`** (`MEDIAtoVIRCON song.mid`): every note becomes a V32SYNTH note, quantized to `--grid` (sixteenth notes unless you say otherwise), with up to `--voices` notes at once. Every MIDI channel gets a line of its own while there are enough; where more notes sound at once, inner notes of chords are left out first, and comments in the file count what was kept of each channel. General MIDI instruments and drums map to starting instruments at the top of the file: edit their waves, envelopes and volumes to taste. The song is named `main` and loops; the first tempo of the file is kept.
- **`.tone` to a sound** (`MEDIAtoVIRCON song.tone`, `-o song.wav`): the song or sound effect is played through the same voice model as the player in the game, so the `.vsnd` or `.wav` sounds as the game will. Use it to preview a tone file, or to record a track for a game that plays sounds rather than running the player. `--song` picks a song or sound effect (the first song otherwise). A looping song gives one pass, or `--loops` passes, ending where it starts, so the sound loops cleanly; anything else gets its release tail. A warning names a mix loud enough to clip.
- **`.tone` to an MP3** (`TONEtoMP3 song.tone`, `-o song.mp3` or `--to mp3`): the same song, made for listening. A looping song plays its passes and then fades out over 8 more seconds of the loop, the loudest sample is brought to -1 dBFS, and the title tag is the song's name. `--fade`, `--peak` and `--title` change these; `--fade` and `--peak` work for `.wav` and `.vsnd` too.
- **MIDI straight to a sound** (`--to vsnd` or `-o song.vsnd`): the two steps at once.

Without `--fade` and `--peak`, the `.tone`, `.wav` and `.vsnd` results are the same, byte for byte, as v32lua's `v32tone midi`, `v32tone render` and `v32tone bake`.

## Tile maps

A map drawn in Tiled becomes one `.vmap` file for each tile layer, named after the layer: 32-bit little-endian words with no header, row by row, each the tile's id minus the map's first id (an empty place and tile 0 are both 0). These are the files `tiled2vircon` writes, and `MEDIAtoVIRCON map.tmx -o folder` takes the same arguments; the folder must exist. Without `-o` the files go beside the map. `-o name.vmap` writes one layer: the only one, or the one `--layer` names. Several maps can share an output folder; two that would write the same file are an error. Layer data may be CSV, Base64 (plain, zlib or gzip) or XML, and layers inside groups are read too. Infinite maps and zstd are refused; flipped or turned tiles lose those marks, with a warning. FFmpeg takes no part. The tile map directives of the v32 compilers (and of v32as) can name such a `.vmap`, with its width in tiles.

## Format-named aliases

Installed as symlinks (copies on Windows): `PNGtoVTEX`, `JPGtoVTEX`, `JPEGtoVTEX`, `GIFtoVTEX`, `BMPtoVTEX`, `TGAtoVTEX`, `WAVtoVSND`, `MP3toVSND`, `OGGtoVSND`, `FLACtoVSND`, `M4AtoVSND`, `MIDtoTONE`, `MIDtoVSND`, `TONEtoVSND`, `TONEtoWAV`, `TONEtoMP3` and `TMXtoVMAP`. Any `<FMT>toVTEX` (image) or `<FMT>toVSND` (sound) name works, in any letter case, and fixes the input format; `-f` overrides it. For music, `MIDtoTONE`, `<FMT>toVSND`, `<FMT>toWAV` and `<FMT>toMP3` (`MID`, `MIDI` or `TONE`) also say what to make; `--to` overrides that. None of these collide with the stock tool names.

## Compared with the stock converters

`-o`, `-r`, `-v` and `--version` work as they do there. On the stock test files and a set of PNG and 44100 Hz WAV variants the output is byte-for-byte the same. When the sample rate has to change, FFmpeg's resampler is used, so samples differ slightly from the stock (SDL) result.

## Limits and notes

- Textures are at most 1024x1024; sounds hold 1 to 268435456 samples (the limit for all the sounds of a cartridge together). A cartridge also takes at most 256 textures and 1024 sounds, and this converter, working file by file, does not check those totals. BIOS sounds are at most 1048576 samples: use `--bios` to enforce that.
- 16-bit images keep the high byte of each sample. JPEG and lossy WebP colours can differ slightly from other decoders.
- Animated WebP needs FFmpeg 9.0 or later.
- Output rates other than 44100 Hz are allowed but warned about.
- Windows: the program needs the FFmpeg DLLs, so run it from MSYS2 or put its `bin` directory on the `PATH`. Or configure with `-DM2V_INSTALL_DLLS=ON`: `cmake --install` then puts the DLLs it loads (FFmpeg's among them, none of Windows' own) beside it (CMake 3.21 or later). It is off by default because FFmpeg's build carries licence terms of its own.
- MIDI files with SMPTE time are not read. A MIDI file's tempo changes become `t` commands in every line, in whole BPM and on the grid.
- `-r` does not apply to music: V32SYNTH plays at 44100 Hz.
