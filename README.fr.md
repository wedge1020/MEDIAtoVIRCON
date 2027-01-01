# MEDIAtoVIRCON

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md)

Convertisseur multimédia tout-en-un pour la console virtuelle [Vircon32](https://www.vircon32.com) : les images deviennent des textures (`.vtex`), les sons des sons (`.vsnd`) et les fichiers MIDI des fichiers de tons V32SYNTH (`.tone`), qu'il sait aussi jouer en sons (`.vsnd`, `.wav`, `.mp3`) ; les cartes Tiled (`.tmx`) deviennent des fichiers de carte de tuiles (`.vmap`). Un compagnon communautaire de `png2vircon`, `wav2vircon` et `tiled2vircon`.

`MEDIAtoVIRCON --version` affiche `20270101-release`. La version est définie une seule fois, sous le nom `VERSION` dans `inc/MEDIAtoVIRCON.h` ; `make version VERSION=...` l'inscrit dans les pages de manuel, les README et `CHANGES.md`.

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

Un compilateur C, pkg-config, FFmpeg 5.1 ou plus récent. Les conversions de musique n'utilisent pas FFmpeg, sauf pour écrire du MP3, ce qui demande un FFmpeg avec un encodeur MP3 (en général libmp3lame).

## Compilation

```sh
make                      # bin/MEDIAtoVIRCON   (BSD: gmake)
make test
make install              # ~/bin;  make sysinstall -> /usr/local
```

**Zips de publication sur votre propre ordinateur.** `make release-build` crée le zip de publication de ce système, le
teste et le place dans `build/dist/`, comme le workflow de publication ; `make release-upload` l'ajoute à la version
publiée sur GitHub, avec sa somme de contrôle (il demande d'abord, et a besoin de `gh`). C'est pour quand GitHub n'a
pas de Mac libre : les zips macOS du workflow sont facultatifs. Sur un Mac, `MAC_ARCH=x86_64` ou `arm64` crée celui de
l'autre type ; mais les bibliothèques Homebrew sont d'un seul type, donc chaque zip se crée sur son type de Mac. `make
archive` copie aussi ces zips dans `../`.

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
MEDIAtoVIRCON theme.mid                 # theme.tone (V32SYNTH)
MEDIAtoVIRCON -o theme.vsnd theme.tone  # le fichier de tons joué en son
TONEtoMP3 --song theme song.tone       # song.mp3, à écouter hors du jeu
MEDIAtoVIRCON -o maps level.tmx        # maps/LAYER.vmap pour chaque couche de tuiles
MEDIAtoVIRCON level.tmx                # la même chose, à côté de level.tmx
TMXtoVMAP --layer Walls -o walls.vmap level.tmx  # une seule couche
```

| Option | Signification |
|---|---|
| `-o <file>` | fichier de sortie (une seule entrée) ; pour les cartes, un dossier ou un fichier `.vmap` |
| `-f, --format <fmt>; --png, --wav, ...` | format d'entrée au lieu de la détection (`-f auto` détecte) |
| `--list-formats, --identify` | lister les formats ; seulement identifier chaque entrée |
| `-s <W>x<H>` | redimensionner une image |
| `--fit` | réduire ce qui dépasse 1024x1024, en gardant les proportions |
| `--filter lanczos\|point` | filtre de redimensionnement (lanczos par défaut) |
| `--frame <n>` | image d'un fichier qui en contient plusieurs, à partir de 0 |
| `--bios` | appliquer la limite du son de BIOS (1048576 échantillons) |
| `-r <rate>` | fréquence de sortie (44100 par défaut ; 0 garde celle d'entrée) |
| `-t, --to tone\|vsnd\|wav\|mp3` | ce que devient une entrée musicale (par défaut : l'extension de `-o`, sinon `.tone` depuis MIDI et `.vsnd` depuis `.tone`) |
| `--grid <n>` | les notes MIDI sont calées sur des 1/n : 1, 2, 4, 8, 16 (par défaut), 32 ou 64 |
| `--voices <n>` | nombre maximal de notes MIDI simultanées, de 1 à 8 (8 par défaut) ; les autres sont ignorées |
| `--song <name>` | morceau ou effet d'un `.tone` à jouer en son (par défaut : le premier morceau) |
| `--loops <n>` | passages d'un morceau en boucle dans un son, de 1 à 100 (1 par défaut) |
| `--fade <secondes>` | fondu d'un morceau en boucle sur cette durée supplémentaire de sa boucle, de 0 à 60 (par défaut : 8 en MP3, sinon 0) |
| `--peak <dB>\|off` | amène l'échantillon le plus fort à ce niveau, de -60 à 0 dBFS (par défaut : -1 en MP3, sinon `off`) |
| `--title <texte>` | titre d'un MP3 (par défaut : le nom du morceau) |
| `--layer <name>` | la seule couche d'une carte à convertir |
| `-v, -h, --version` | mode détaillé, aide, versions |

## Formats d'entrée

Images: PNG, JPEG, GIF, BMP, TIFF, WebP, TGA, Netpbm, PCX, ICO, XPM.
Sons: WAV, MP3, Ogg (Vorbis/Opus/FLAC), FLAC, AIFF, AU, M4A/MP4, AAC, WMA, VOC.
Musique : fichiers MIDI standard (`.mid`, `.midi`), fichiers de tons V32SYNTH (`.tone`).
Cartes : cartes Tiled (`.tmx`).
Ce qui peut être décodé dépend de la compilation de votre FFmpeg (sauf la musique). La détection se fait d'abord par le contenu, puis par l'extension ; un `.tone` se reconnaît à son extension.

## Musique : MIDI et V32SYNTH

V32SYNTH est le synthétiseur de tons commun à v32lua, v32cc, v32c++, V32BASIC et v32as : un fichier texte `.tone` contient des instruments et des morceaux, le compilateur place de petites tables d'ondes et des listes de notes dans la cartouche (`#tone`, `--#tone`, `'$TONE`, `%tone`), et un lecteur dans le jeu les fait sonner sur les canaux sonores de la console. Un morceau tient en quelques kilo-octets là où la même musique enregistrée en `.vsnd` prend des méga-octets. Le format est décrit dans le `SYNTH.md` de chaque compilateur.

- **De MIDI à `.tone`** (`MEDIAtoVIRCON song.mid`) : chaque note devient une note V32SYNTH, calée sur `--grid` (doubles croches sauf indication contraire), avec au plus `--voices` notes à la fois. Chaque canal MIDI reçoit sa propre ligne tant qu'il y en a assez ; là où plus de notes sonnent à la fois, les notes intérieures des accords sont omises en premier, et des commentaires dans le fichier comptent ce qui est gardé de chaque canal. Les instruments et percussions General MIDI deviennent des instruments de départ en tête du fichier : réglez leurs ondes, enveloppes et volumes à votre goût. Le morceau s'appelle `main` et boucle ; le premier tempo du fichier est gardé.
- **De `.tone` à un son** (`MEDIAtoVIRCON song.tone`, `-o song.wav`) : le morceau ou l'effet est joué par le même modèle de voix que le lecteur du jeu, donc le `.vsnd` ou le `.wav` sonne comme dans le jeu. Utile pour écouter un fichier de tons, ou pour enregistrer une piste pour un jeu qui joue des sons au lieu d'utiliser le lecteur. `--song` choisit le morceau ou l'effet (sinon le premier morceau). Un morceau en boucle donne un passage, ou `--loops` passages, et finit là où il commence, pour que le son boucle sans coupure ; le reste garde sa queue de relâchement. Un avertissement signale un mélange assez fort pour saturer.
- **De `.tone` à un MP3** (`TONEtoMP3 song.tone`, `-o song.mp3` ou `--to mp3`) : le même morceau, préparé pour l'écoute. Un morceau en boucle joue ses passages puis s'éteint en fondu sur 8 secondes de plus de la boucle, l'échantillon le plus fort est amené à -1 dBFS et le titre est le nom du morceau. `--fade`, `--peak` et `--title` changent cela ; `--fade` et `--peak` valent aussi pour `.wav` et `.vsnd`.
- **De MIDI directement à un son** (`--to vsnd` ou `-o song.vsnd`) : les deux étapes d'un coup.

Sans `--fade` ni `--peak`, les `.tone`, `.wav` et `.vsnd` sont identiques, octet pour octet, à ceux de `v32tone midi`, `v32tone render` et `v32tone bake` de v32lua.

## Cartes de tuiles

Une carte dessinée dans Tiled devient un fichier `.vmap` par couche de tuiles, au nom de la couche : des mots de 32 bits petit-boutistes sans en-tête, rangée par rangée, chacun l'identifiant de la tuile moins le premier identifiant de la carte (une case vide et la tuile 0 valent 0). Ce sont les fichiers qu'écrit `tiled2vircon`, et `MEDIAtoVIRCON map.tmx -o dossier` prend les mêmes arguments ; le dossier doit exister. Sans `-o`, les fichiers sont placés à côté de la carte. `-o nom.vmap` écrit une seule couche : l'unique, ou celle que nomme `--layer`. Plusieurs cartes peuvent partager le dossier de sortie ; que deux d'entre elles écrivent le même fichier est une erreur. Les données de la couche peuvent être en CSV, en Base64 (brut, zlib ou gzip) ou en XML, et les couches dans des groupes sont lues aussi. Les cartes infinies et zstd sont refusées ; les tuiles retournées ou tournées perdent ces marques, avec un avertissement. FFmpeg n'intervient pas. Les directives de carte de tuiles des compilateurs v32 (et de v32as) acceptent un tel `.vmap`, avec sa largeur en tuiles.

## Alias par format

Installés comme liens symboliques (copies sous Windows) : `PNGtoVTEX`, `JPGtoVTEX`, `JPEGtoVTEX`, `GIFtoVTEX`, `BMPtoVTEX`, `TGAtoVTEX`, `WAVtoVSND`, `MP3toVSND`, `OGGtoVSND`, `FLACtoVSND`, `M4AtoVSND`, `MIDtoTONE`, `MIDtoVSND`, `TONEtoVSND`, `TONEtoWAV`, `TONEtoMP3` et `TMXtoVMAP`. Tout nom `<FMT>toVTEX` (image) ou `<FMT>toVSND` (son), quelle que soit la casse, fixe le format d'entrée ; `-f` l'emporte. Pour la musique, `MIDtoTONE`, `<FMT>toVSND`, `<FMT>toWAV` et `<FMT>toMP3` (`MID`, `MIDI` ou `TONE`) disent aussi quoi produire ; `--to` l'emporte. Aucun ne reprend le nom d'un outil officiel.

## Par rapport aux convertisseurs officiels

`-o`, `-r`, `-v` et `--version` fonctionnent de la même façon. Sur les fichiers de test officiels et plusieurs variantes de PNG et de WAV à 44100 Hz, la sortie est identique octet par octet. Quand la fréquence doit changer, le rééchantillonneur de FFmpeg est utilisé : les échantillons diffèrent légèrement.

## Limites et remarques

- Les textures font au plus 1024x1024 ; les sons contiennent de 1 à 268435456 échantillons (la limite pour tous les sons d'une cartouche réunis). Une cartouche accepte aussi au plus 256 textures et 1024 sons : le convertisseur, qui travaille fichier par fichier, ne vérifie pas ces totaux. Un son de BIOS fait au plus 1048576 échantillons : `--bios` l'impose.
- Les images 16 bits gardent l'octet de poids fort de chaque échantillon. Les couleurs JPEG et WebP avec perte peuvent différer légèrement d'autres décodeurs.
- Le WebP animé nécessite FFmpeg 9.0 ou plus récent.
- Les fréquences autres que 44100 Hz sont acceptées, avec un avertissement.
- Windows : les DLL de FFmpeg sont nécessaires ; lancez le programme depuis MSYS2 ou ajoutez son dossier `bin` au `PATH`. Ou configurez avec `-DM2V_INSTALL_DLLS=ON` : `cmake --install` place alors à côté de lui les DLL qu'il charge (celles de FFmpeg comprises, aucune de celles de Windows ; CMake 3.21 ou plus récent). C'est désactivé par défaut, car la compilation de FFmpeg a ses propres conditions de licence.
- Les fichiers MIDI en temps SMPTE ne sont pas lus. Les changements de tempo d’un MIDI deviennent des commandes `t` dans chaque ligne, en BPM entiers et calées sur la grille.
- `-r` ne s'applique pas à la musique : V32SYNTH joue à 44100 Hz.
