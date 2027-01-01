# MEDIAtoVIRCON

[English](README.md) | [Español](README.es.md) | [Français](README.fr.md)

Conversor multimedia todo en uno para la consola virtual [Vircon32](https://www.vircon32.com): las imágenes pasan a texturas (`.vtex`), los sonidos a sonidos (`.vsnd`) y los archivos MIDI a archivos de tonos V32SYNTH (`.tone`), que también puede tocar en sonidos (`.vsnd`, `.wav`, `.mp3`); los mapas de Tiled (`.tmx`) pasan a archivos de mapa de tiles (`.vmap`). Un complemento comunitario de `png2vircon`, `wav2vircon` y `tiled2vircon`.

`MEDIAtoVIRCON --version` imprime `20270101-release`. La versión se define una sola vez, como `VERSION` en `inc/MEDIAtoVIRCON.h`; `make version VERSION=...` la graba en las páginas de manual, los README y `CHANGES.md`.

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

Un compilador de C, pkg-config, FFmpeg 5.1 o posterior. Las conversiones de música no usan FFmpeg, salvo para escribir MP3, que requiere un FFmpeg con codificador MP3 (normalmente libmp3lame).

## Compilación

```sh
make                      # bin/MEDIAtoVIRCON   (BSD: gmake)
make test
make install              # ~/bin;  make sysinstall -> /usr/local
```

**Zips de publicación en tu propio ordenador.** `make release-build` crea el zip de publicación de este sistema, lo
prueba y lo deja en `build/dist/`, como el flujo de trabajo de publicación; `make release-upload` lo añade a la
versión publicada en GitHub, con su suma de comprobación (pregunta antes, y necesita `gh`). Sirve para cuando GitHub
no tiene un Mac libre: los zips de macOS del flujo de trabajo son opcionales. En un Mac, `MAC_ARCH=x86_64` o `arm64`
crea el del otro tipo; pero las bibliotecas de Homebrew son de un solo tipo, así que cada zip se crea en su tipo de
Mac. `make archive` también copia estos zips a `../`.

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
MEDIAtoVIRCON theme.mid                 # theme.tone (V32SYNTH)
MEDIAtoVIRCON -o theme.vsnd theme.tone  # el archivo de tonos tocado en un sonido
TONEtoMP3 --song theme song.tone       # song.mp3, para escuchar fuera del juego
MEDIAtoVIRCON -o maps level.tmx        # maps/LAYER.vmap por cada capa de tiles
MEDIAtoVIRCON level.tmx                # lo mismo, junto a level.tmx
TMXtoVMAP --layer Walls -o walls.vmap level.tmx  # una sola capa
```

| Opción | Significado |
|---|---|
| `-o <file>` | archivo de salida (una sola entrada); para mapas, una carpeta o un archivo `.vmap` |
| `-f, --format <fmt>; --png, --wav, ...` | formato de entrada en vez de autodetección (`-f auto` detecta) |
| `--list-formats, --identify` | listar formatos; solo informar de cada entrada |
| `-s <W>x<H>` | redimensionar una imagen |
| `--fit` | reducir lo que supere 1024x1024, conservando proporciones |
| `--filter lanczos\|point` | filtro de redimensionado (por defecto lanczos) |
| `--frame <n>` | fotograma de un archivo con varias imágenes, desde 0 |
| `--bios` | aplicar el límite del sonido de BIOS (1048576 muestras) |
| `-r <rate>` | frecuencia de salida (por defecto 44100; 0 conserva la original) |
| `-t, --to tone\|vsnd\|wav\|mp3` | en qué se convierte una entrada de música (por defecto: la extensión de `-o`, si no `.tone` desde MIDI y `.vsnd` desde `.tone`) |
| `--grid <n>` | las notas MIDI se ajustan a 1/n: 1, 2, 4, 8, 16 (por defecto), 32 o 64 |
| `--voices <n>` | máximo de notas MIDI a la vez, de 1 a 8 (por defecto 8); las demás se descartan |
| `--song <name>` | canción o efecto de un `.tone` que se toca en un sonido (por defecto: la primera canción) |
| `--loops <n>` | pasadas de una canción en bucle dentro de un sonido, de 1 a 100 (por defecto 1) |
| `--fade <segundos>` | desvanece una canción en bucle durante este tiempo más de su bucle, de 0 a 60 (por defecto: 8 para MP3, si no 0) |
| `--peak <dB>\|off` | lleva la muestra más alta a este nivel, de -60 a 0 dBFS (por defecto: -1 para MP3, si no `off`) |
| `--title <texto>` | etiqueta de título de un MP3 (por defecto: el nombre de la canción) |
| `--layer <name>` | la única capa de un mapa que se convierte |
| `-v, -h, --version` | detallado, ayuda, versiones |

## Formatos de entrada

Imágenes: PNG, JPEG, GIF, BMP, TIFF, WebP, TGA, Netpbm, PCX, ICO, XPM.
Sonidos: WAV, MP3, Ogg (Vorbis/Opus/FLAC), FLAC, AIFF, AU, M4A/MP4, AAC, WMA, VOC.
Música: archivos MIDI estándar (`.mid`, `.midi`), archivos de tonos V32SYNTH (`.tone`).
Mapas: mapas de Tiled (`.tmx`).
Lo que se puede decodificar depende de cómo esté compilado FFmpeg (salvo la música). Se detecta primero por contenido y luego por extensión; un `.tone` se reconoce por su extensión.

## Música: MIDI y V32SYNTH

V32SYNTH es el sintetizador de tonos que comparten v32lua, v32cc, v32c++, V32BASIC y v32as: un archivo de texto `.tone` contiene instrumentos y canciones, el compilador pone pequeñas tablas de ondas y listas de notas en el cartucho (`#tone`, `--#tone`, `'$TONE`, `%tone`) y un reproductor dentro del juego las hace sonar en los canales de sonido de la consola. Una canción ocupa unos pocos kilobytes donde la misma música grabada como `.vsnd` ocupa megabytes. El formato se describe en el `SYNTH.md` de cada compilador.

- **De MIDI a `.tone`** (`MEDIAtoVIRCON song.mid`): cada nota pasa a ser una nota V32SYNTH, ajustada a `--grid` (semicorcheas si no se indica otra cosa), con hasta `--voices` notas a la vez. Cada canal MIDI recibe una línea propia mientras alcancen; donde suenan más notas a la vez, se omiten primero las notas interiores de los acordes, y los comentarios del archivo cuentan lo que se conservó de cada canal. Los instrumentos y la percusión General MIDI se asignan a instrumentos iniciales al principio del archivo: ajuste sus ondas, envolventes y volúmenes a su gusto. La canción se llama `main` y se repite en bucle; se conserva el primer tempo del archivo.
- **De `.tone` a un sonido** (`MEDIAtoVIRCON song.tone`, `-o song.wav`): la canción o el efecto se toca con el mismo modelo de voces que el reproductor del juego, así que el `.vsnd` o el `.wav` suena como sonará en el juego. Sirve para escuchar un archivo de tonos o para grabar una pista para un juego que reproduce sonidos en lugar de usar el reproductor. `--song` elige la canción o el efecto (si no, la primera canción). Una canción en bucle da una pasada, o `--loops` pasadas, y termina donde empieza, de modo que el sonido se repite sin cortes; lo demás conserva su cola de liberación. Un aviso indica una mezcla tan fuerte que satura.
- **De `.tone` a un MP3** (`TONEtoMP3 song.tone`, `-o song.mp3` o `--to mp3`): la misma canción, preparada para escucharla. Una canción en bucle toca sus pasadas y luego se desvanece durante 8 segundos más del bucle, la muestra más alta se lleva a -1 dBFS y el título es el nombre de la canción. `--fade`, `--peak` y `--title` lo cambian; `--fade` y `--peak` sirven también para `.wav` y `.vsnd`.
- **De MIDI directamente a un sonido** (`--to vsnd` o `-o song.vsnd`): los dos pasos a la vez.

Sin `--fade` ni `--peak`, los `.tone`, `.wav` y `.vsnd` son idénticos, byte a byte, a los de `v32tone midi`, `v32tone render` y `v32tone bake` de v32lua.

## Mapas de tiles

Un mapa dibujado en Tiled pasa a ser un archivo `.vmap` por cada capa de tiles, con el nombre de la capa: palabras de 32 bits little-endian sin cabecera, fila por fila, cada una el id del tile menos el primer id del mapa (un hueco vacío y el tile 0 valen 0). Son los archivos que escribe `tiled2vircon`, y `MEDIAtoVIRCON map.tmx -o carpeta` admite los mismos argumentos; la carpeta debe existir. Sin `-o` los archivos quedan junto al mapa. `-o nombre.vmap` escribe una sola capa: la única, o la que nombra `--layer`. Varios mapas pueden compartir la carpeta de salida; que dos escriban el mismo archivo es un error. Los datos de la capa pueden ser CSV, Base64 (sin comprimir, zlib o gzip) o XML, y también se leen las capas dentro de grupos. Los mapas infinitos y zstd se rechazan; los tiles volteados o girados pierden esas marcas, con un aviso. FFmpeg no interviene. Las directivas de mapa de tiles de los compiladores v32 (y de v32as) admiten un `.vmap` así, con su ancho en tiles.

## Alias por formato

Se instalan como enlaces simbólicos (copias en Windows): `PNGtoVTEX`, `JPGtoVTEX`, `JPEGtoVTEX`, `GIFtoVTEX`, `BMPtoVTEX`, `TGAtoVTEX`, `WAVtoVSND`, `MP3toVSND`, `OGGtoVSND`, `FLACtoVSND`, `M4AtoVSND`, `MIDtoTONE`, `MIDtoVSND`, `TONEtoVSND`, `TONEtoWAV`, `TONEtoMP3` y `TMXtoVMAP`. Cualquier nombre `<FMT>toVTEX` (imagen) o `<FMT>toVSND` (sonido), en mayúsculas o minúsculas, fija el formato de entrada; `-f` lo anula. Para la música, `MIDtoTONE`, `<FMT>toVSND`, `<FMT>toWAV` y `<FMT>toMP3` (`MID`, `MIDI` o `TONE`) indican además qué se crea; `--to` lo anula. Ninguno coincide con los nombres de las herramientas oficiales.

## Comparación con los conversores oficiales

`-o`, `-r`, `-v` y `--version` funcionan igual. Con los archivos de prueba oficiales y varias variantes de PNG y WAV a 44100 Hz la salida es idéntica byte a byte. Si hay que cambiar la frecuencia se usa el remuestreador de FFmpeg, por lo que las muestras difieren ligeramente.

## Límites y notas

- Las texturas miden como máximo 1024x1024; los sonidos tienen de 1 a 268435456 muestras (el límite de todos los sonidos de un cartucho juntos). Un cartucho admite además como máximo 256 texturas y 1024 sonidos: el conversor, que trabaja archivo por archivo, no comprueba esos totales. Un sonido de BIOS tiene como máximo 1048576 muestras: use `--bios` para exigirlo.
- Las imágenes de 16 bits conservan el byte alto de cada muestra. Los colores de JPEG y WebP con pérdida pueden diferir ligeramente de otros decodificadores.
- WebP animado requiere FFmpeg 9.0 o posterior.
- Se admiten frecuencias distintas de 44100 Hz, con un aviso.
- Windows: se necesitan las DLL de FFmpeg; ejecútelo desde MSYS2 o añada su directorio `bin` al `PATH`. O configure con `-DM2V_INSTALL_DLLS=ON`: `cmake --install` pone entonces a su lado las DLL que carga (las de FFmpeg entre ellas, ninguna de las del propio Windows; CMake 3.21 o posterior). Está desactivado por defecto porque la compilación de FFmpeg tiene sus propias condiciones de licencia.
- No se leen archivos MIDI con tiempo SMPTE. Los cambios de tempo de un MIDI pasan a ser órdenes `t` en cada línea, en BPM enteros y ajustadas a la cuadrícula.
- `-r` no se aplica a la música: V32SYNTH suena a 44100 Hz.
