**MEDIAtoVIRCON** is an all-in-one media converter for [Vircon32](https://www.vircon32.com), written in C: images become textures (`.vtex`), sounds become sounds (`.vsnd`), Tiled maps become tile maps (`.vmap`), and MIDI files become V32SYNTH music (`.tone`). It is a community companion to the stock `png2vircon` and `wav2vircon`: one program, any format [FFmpeg](https://ffmpeg.org) can decode.

## What it does

- **Many input formats, one program.** Images: PNG, JPEG, GIF, BMP, TIFF, WebP, TGA, Netpbm, PCX, ICO and XPM. Sounds: WAV, MP3, Ogg (Vorbis, Opus, FLAC), FLAC, AIFF, AU, M4A/MP4, AAC, WMA and VOC. What can really be decoded depends on how your FFmpeg was built (`--list-formats` lists them).
- **It finds the format by itself.** Detection goes by content first, then by extension. `-f FORMAT`, or `--png`, `--wav`, `--jpeg` and so on, say what the input is instead; `--identify` only reports what each file is.
- **Images:** `-s WIDTHxHEIGHT` resizes (Lanczos, or `--filter point` for pixel art), `--fit` shrinks anything over the 1024x1024 texture limit while keeping its proportions, `--frame N` picks a frame of a GIF, ICO or animated WebP, and a camera's rotation (EXIF orientation) is applied.
- **Sounds:** `-r RATE` sets the output sample rate (44100 Hz, Vircon32's own, by default; `-r 0` keeps the input's), and `--bios` enforces the BIOS sound limit of 1048576 samples.
- **Format-named aliases.** Run under a name such as `<FMT>toVTEX` or `<FMT>toVSND` (`PNGtoVTEX`, `JPEGtoVTEX`, `WAVtoVSND`, `MP3toVSND`, ...) and the input is read as that format. The zip carries `PNGtoVTEX`, `JPGtoVTEX`, `JPEGtoVTEX`, `GIFtoVTEX`, `BMPtoVTEX`, `TGAtoVTEX`, `WAVtoVSND`, `MP3toVSND`, `OGGtoVSND`, `FLACtoVSND` and `M4AtoVSND`, for music `MIDtoTONE`, `MIDtoVSND`, `TONEtoVSND`, `TONEtoWAV` and `TONEtoMP3`, and for maps `TMXtoVMAP`; none of them collides with a stock tool name.
- **Music.** A MIDI file becomes a V32SYNTH `.tone` file, and a `.tone` or MIDI file plays into a `.vsnd`, `.wav` or `.mp3`, sounding as the cartridge does. `--song`, `--loops`, `--fade` and `--peak` say what is played and how it ends.
- **Tile maps.** A [Tiled](https://www.mapeditor.org) `.tmx` map becomes one `.vmap` for each tile layer, the files the stock `tiled2vircon` writes; `--layer` picks one. Layer data may be CSV, Base64 (plain, zlib or gzip) or XML.
- **Stock-compatible output.** `-o`, `-r`, `-v` and `--version` work as in the stock converters. On the stock test files and on a set of PNG and 44100 Hz WAV variants the output is byte for byte the same as theirs. When a sound's rate has to change, FFmpeg's resampler is used, so the samples differ slightly from the stock (SDL) result.
- **Used by the other tools.** The build scripts that v32as, v32cc, v32c++ and v32lua generate call it for the media the stock tools cannot read (anything but PNG and WAV).
- **Documented.** The README and the `MEDIAtoVIRCON(1)` manual page come in English, Spanish and French.

Textures are at most 1024x1024 and sounds hold 1 to 268435456 samples (the limit for all the sounds of a cartridge together); the converter works file by file and does not check a cartridge's totals (at most 256 textures and 1024 sounds). Output sample rates other than 44100 Hz are allowed but warned about.

## Downloads

Pick the zip for your system: `MEDIAtoVIRCON-@VERSION@-<os>-<arch>.zip`.

| System | Architectures |
| --- | --- |
| Windows | x86_64; arm64 when its (optional) build succeeded |
| macOS | x86_64 (Intel), arm64 (Apple silicon), once they are built: GitHub does not always have a Mac free |
| Linux | x86_64, arm64, armv7 and armv8 (Raspberry Pi) |
| OpenBSD 7.9, Haiku R1/beta6 | included when their (optional) builds succeeded |

Each zip unpacks straight into your `v32tools` folder (`/usr/local/Vircon32/v32tools`, or `C:\Program Files\Vircon32\v32tools` on Windows), or anywhere on your `PATH`. It holds `MEDIAtoVIRCON` and its format-named aliases (symbolic links; copies on Windows), the `LICENSE`, and under `docs/MEDIAtoVIRCON/` the READMEs, `CHANGES.md` and the manual pages (English, and Spanish and French in `man/es/` and `man/fr/`). Check a download against `SHA256SUMS.txt`.

**FFmpeg is not in the zips.** The program uses the FFmpeg libraries of your system (5.1 or later), and each zip is linked against the version of the machine that built it, so it runs where that same FFmpeg major version is installed:

| Zip | Built against | Install FFmpeg with |
| --- | --- | --- |
| Linux x86_64, arm64 | Ubuntu 24.04: FFmpeg 6.1 (`libavformat.so.60`) | `sudo apt install ffmpeg` on Ubuntu 24.04 |
| Linux armv7, armv8 (Raspberry Pi) | Debian 12 "bookworm": FFmpeg 5.1 (`libavformat.so.59`) | `sudo apt install ffmpeg` on Raspberry Pi OS (Debian 12) |
| macOS | Homebrew's current `ffmpeg` | `brew install ffmpeg` |
| Windows | MSYS2's `ffmpeg` | in an MSYS2 UCRT64 shell (CLANGARM64 for arm64): `pacman -S mingw-w64-ucrt-x86_64-ffmpeg`; run the program from that shell, or put its `bin` directory on your `PATH` |
| OpenBSD, Haiku | the system's FFmpeg | `pkg_add ffmpeg` on OpenBSD, `pkgman install ffmpeg6_devel` on Haiku |

The Windows zip does not carry FFmpeg's DLLs, because an FFmpeg build has licence terms of its own. On any other system, or with another FFmpeg, build from source: you need a C compiler, `pkg-config` and FFmpeg's development files (the README lists the packages for each system), then `make` (`gmake` on the BSDs) and `make test`.

## What's new since 20261207-release

- **MIDI to `.tone`**: the note grid (`--grid`) and the number of voices (`--voices`) can be chosen, every channel keeps its instrument while there are enough voices, and tempo changes are kept.
- **`.tone` and MIDI files to sounds**: into `.vsnd`, `.wav`, or `.mp3` where your FFmpeg has an MP3 encoder. For MP3, a looping song fades out and the level is raised to -1 dBFS unless you say otherwise.
- **V32SYNTH** is the synth that v32as, v32cc, v32c++, v32lua, v32csharp and V32BASIC share. The music conversions need none of FFmpeg's codecs, except for MP3.
- **Tiled maps to `.vmap`** (`TMXtoVMAP`). The tile map directives of the v32 compilers and v32as take a `.vmap`, with its width in tiles, or the `.tmx` itself.
- **New aliases**: `MIDtoTONE`, `MIDtoVSND`, `TONEtoVSND`, `TONEtoWAV`, `TONEtoMP3` and `TMXtoVMAP`.
- Building on Windows: `-DM2V_INSTALL_DLLS=ON` has `cmake --install` put the DLLs that MEDIAtoVIRCON loads beside it.

The conversions of images and recorded sounds have not changed. See [CHANGES.md](https://github.com/wedge1020/MEDIAtoVIRCON/blob/main/CHANGES.md) for the full history.

## Quick start

```sh
MEDIAtoVIRCON ship.png music.mp3         # ship.vtex, music.vsnd
MEDIAtoVIRCON -o title.vtex --fit photo.jpg
MEDIAtoVIRCON -s 64x64 --filter point sprite.bmp
MEDIAtoVIRCON --frame 3 walk.gif
MEDIAtoVIRCON --identify *               # what is each file?
MEDIAtoVIRCON song.mid                   # song.tone, for V32SYNTH
MEDIAtoVIRCON -o song.mp3 song.tone      # listen to it anywhere
MEDIAtoVIRCON level.tmx -o maps          # maps/LAYER.vmap for each layer (the folder must exist)
JPEGtoVTEX photo.jpg                     # the format comes from the program's name
```

See the [README](https://github.com/wedge1020/MEDIAtoVIRCON#readme) for every option and the limits, and `man MEDIAtoVIRCON`. Bug reports and feature requests are welcome in the issues.
