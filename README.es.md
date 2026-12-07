# MEDIAtoVIRCON

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md)

Conversor multimedia todo en uno para la consola virtual [Vircon32](https://www.vircon32.com): las imágenes pasan a texturas (`.vtex`) y los sonidos a sonidos (`.vsnd`). Un complemento comunitario de `png2vircon` y `wav2vircon`.

`MEDIAtoVIRCON --version` imprime `20261207-release`. La versión se define una sola vez, como `VERSION` en `inc/MEDIAtoVIRCON.h`; `make version VERSION=...` la graba en las páginas de manual, los README y `CHANGES.md`.

## Requisitos

| Sistema | Paquetes |
|---|---|
| Debian / Ubuntu | `sudo apt install build-essential pkg-config libavformat-dev libavcodec-dev libswscale-dev libswresample-dev libavutil-dev` |
| Fedora | `sudo dnf install gcc make pkgconf ffmpeg-free-devel` |
| macOS (Homebrew) | `brew install pkgconf ffmpeg` |
| Windows (MSYS2 UCRT64) | `pacman -S make mingw-w64-ucrt-x86_64-{gcc,cmake,pkgconf,ffmpeg}` |
| FreeBSD | `pkg install gmake pkgconf ffmpeg` |
| OpenBSD | `pkg_add gmake ffmpeg` |
| Haiku | `pkgman install ffmpeg6_devel pkgconfig` |

Un compilador de C, pkg-config, FFmpeg 5.1 o posterior.

## Compilación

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

## Uso

```sh
MEDIAtoVIRCON ship.png music.mp3       # ship.vtex, music.vsnd
MEDIAtoVIRCON -o title.vtex --fit photo.jpg
MEDIAtoVIRCON -s 64x64 --filter point sprite.bmp
MEDIAtoVIRCON --frame 3 walk.gif
MEDIAtoVIRCON -f tga picture.dat       # leer como TGA
MEDIAtoVIRCON --identify *
JPEGtoVTEX photo.jpg                    # formato tomado del nombre del programa
```

| Opción | Significado |
|---|---|
| `-o <file>` | archivo de salida (una sola entrada) |
| `-f, --format <fmt>; --png, --wav, ...` | formato de entrada en vez de autodetección (`-f auto` detecta) |
| `--list-formats, --identify` | listar formatos; solo informar de cada entrada |
| `-s <W>x<H>` | redimensionar una imagen |
| `--fit` | reducir lo que supere 1024x1024, conservando proporciones |
| `--filter lanczos\|point` | filtro de redimensionado (por defecto lanczos) |
| `--frame <n>` | fotograma de un archivo con varias imágenes, desde 0 |
| `--bios` | aplicar el límite del sonido de BIOS (1048576 muestras) |
| `-r <rate>` | frecuencia de salida (por defecto 44100; 0 conserva la original) |
| `-v, -h, --version` | detallado, ayuda, versiones |

## Formatos de entrada

Imágenes: PNG, JPEG, GIF, BMP, TIFF, WebP, TGA, Netpbm, PCX, ICO, XPM.
Sonidos: WAV, MP3, Ogg (Vorbis/Opus/FLAC), FLAC, AIFF, AU, M4A/MP4, AAC, WMA, VOC.
Lo que se puede decodificar depende de cómo esté compilado FFmpeg. Se detecta primero por contenido y luego por extensión.

## Alias por formato

Se instalan como enlaces simbólicos (copias en Windows): `PNGtoVTEX`, `JPGtoVTEX`, `JPEGtoVTEX`, `GIFtoVTEX`, `BMPtoVTEX`, `TGAtoVTEX`, `WAVtoVSND`, `MP3toVSND`, `OGGtoVSND`, `FLACtoVSND` y `M4AtoVSND`. Cualquier nombre `<FMT>toVTEX` (imagen) o `<FMT>toVSND` (sonido), en mayúsculas o minúsculas, fija el formato de entrada; `-f` lo anula. Ninguno coincide con los nombres de las herramientas oficiales.

## Comparación con los conversores oficiales

`-o`, `-r`, `-v` y `--version` funcionan igual. Con los archivos de prueba oficiales y varias variantes de PNG y WAV a 44100 Hz la salida es idéntica byte a byte. Si hay que cambiar la frecuencia se usa el remuestreador de FFmpeg, por lo que las muestras difieren ligeramente.

## Límites y notas

- Las texturas miden como máximo 1024x1024; los sonidos tienen de 1 a 268435456 muestras (el límite de todos los sonidos de un cartucho juntos). Un cartucho admite además como máximo 256 texturas y 1024 sonidos: el conversor, que trabaja archivo por archivo, no comprueba esos totales. Un sonido de BIOS tiene como máximo 1048576 muestras: use `--bios` para exigirlo.
- Las imágenes de 16 bits conservan el byte alto de cada muestra. Los colores de JPEG y WebP con pérdida pueden diferir ligeramente de otros decodificadores.
- WebP animado requiere FFmpeg 9.0 o posterior.
- Se admiten frecuencias distintas de 44100 Hz, con un aviso.
- Windows: se necesitan las DLL de FFmpeg; ejecútelo desde MSYS2 o añada su directorio `bin` al `PATH`.
