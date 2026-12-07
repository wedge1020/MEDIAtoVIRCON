# MEDIAtoVIRCON

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md)

Convertisseur multimédia tout-en-un pour la console virtuelle [Vircon32](https://www.vircon32.com) : les images deviennent des textures (`.vtex`) et les sons des sons (`.vsnd`). Un compagnon communautaire de `png2vircon` et `wav2vircon`.

`MEDIAtoVIRCON --version` affiche `20261207-release`. La version est définie une seule fois, sous le nom `VERSION` dans `inc/MEDIAtoVIRCON.h` ; `make version VERSION=...` l'inscrit dans les pages de manuel, les README et `CHANGES.md`.

## Prérequis

| Système | Paquets |
|---|---|
| Debian / Ubuntu | `sudo apt install build-essential pkg-config libavformat-dev libavcodec-dev libswscale-dev libswresample-dev libavutil-dev` |
| Fedora | `sudo dnf install gcc make pkgconf ffmpeg-free-devel` |
| macOS (Homebrew) | `brew install pkgconf ffmpeg` |
| Windows (MSYS2 UCRT64) | `pacman -S make mingw-w64-ucrt-x86_64-{gcc,cmake,pkgconf,ffmpeg}` |
| FreeBSD | `pkg install gmake pkgconf ffmpeg` |
| OpenBSD | `pkg_add gmake ffmpeg` |
| Haiku | `pkgman install ffmpeg6_devel pkgconfig` |

Un compilateur C, pkg-config, FFmpeg 5.1 ou plus récent.

## Compilation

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

## Utilisation

```sh
MEDIAtoVIRCON ship.png music.mp3       # ship.vtex, music.vsnd
MEDIAtoVIRCON -o title.vtex --fit photo.jpg
MEDIAtoVIRCON -s 64x64 --filter point sprite.bmp
MEDIAtoVIRCON --frame 3 walk.gif
MEDIAtoVIRCON -f tga picture.dat       # lire comme TGA
MEDIAtoVIRCON --identify *
JPEGtoVTEX photo.jpg                    # format tiré du nom du programme
```

| Option | Signification |
|---|---|
| `-o <file>` | fichier de sortie (une seule entrée) |
| `-f, --format <fmt>; --png, --wav, ...` | format d'entrée au lieu de la détection (`-f auto` détecte) |
| `--list-formats, --identify` | lister les formats ; seulement identifier chaque entrée |
| `-s <W>x<H>` | redimensionner une image |
| `--fit` | réduire ce qui dépasse 1024x1024, en gardant les proportions |
| `--filter lanczos\|point` | filtre de redimensionnement (lanczos par défaut) |
| `--frame <n>` | image d'un fichier qui en contient plusieurs, à partir de 0 |
| `--bios` | appliquer la limite du son de BIOS (1048576 échantillons) |
| `-r <rate>` | fréquence de sortie (44100 par défaut ; 0 garde celle d'entrée) |
| `-v, -h, --version` | mode détaillé, aide, versions |

## Formats d'entrée

Images: PNG, JPEG, GIF, BMP, TIFF, WebP, TGA, Netpbm, PCX, ICO, XPM.
Sons: WAV, MP3, Ogg (Vorbis/Opus/FLAC), FLAC, AIFF, AU, M4A/MP4, AAC, WMA, VOC.
Ce qui peut être décodé dépend de la compilation de votre FFmpeg. La détection se fait d'abord par le contenu, puis par l'extension.

## Alias par format

Installés comme liens symboliques (copies sous Windows) : `PNGtoVTEX`, `JPGtoVTEX`, `JPEGtoVTEX`, `GIFtoVTEX`, `BMPtoVTEX`, `TGAtoVTEX`, `WAVtoVSND`, `MP3toVSND`, `OGGtoVSND`, `FLACtoVSND` et `M4AtoVSND`. Tout nom `<FMT>toVTEX` (image) ou `<FMT>toVSND` (son), quelle que soit la casse, fixe le format d'entrée ; `-f` l'emporte. Aucun ne reprend le nom d'un outil officiel.

## Par rapport aux convertisseurs officiels

`-o`, `-r`, `-v` et `--version` fonctionnent de la même façon. Sur les fichiers de test officiels et plusieurs variantes de PNG et de WAV à 44100 Hz, la sortie est identique octet par octet. Quand la fréquence doit changer, le rééchantillonneur de FFmpeg est utilisé : les échantillons diffèrent légèrement.

## Limites et remarques

- Les textures font au plus 1024x1024 ; les sons contiennent de 1 à 268435456 échantillons (la limite pour tous les sons d'une cartouche réunis). Une cartouche accepte aussi au plus 256 textures et 1024 sons : le convertisseur, qui travaille fichier par fichier, ne vérifie pas ces totaux. Un son de BIOS fait au plus 1048576 échantillons : `--bios` l'impose.
- Les images 16 bits gardent l'octet de poids fort de chaque échantillon. Les couleurs JPEG et WebP avec perte peuvent différer légèrement d'autres décodeurs.
- Le WebP animé nécessite FFmpeg 9.0 ou plus récent.
- Les fréquences autres que 44100 Hz sont acceptées, avec un avertissement.
- Windows : les DLL de FFmpeg sont nécessaires ; lancez le programme depuis MSYS2 ou ajoutez son dossier `bin` au `PATH`.
