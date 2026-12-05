#!/bin/sh
# usage: run_tests.sh PATH/TO/MEDIAtoVIRCON
# Inputs are written here byte by byte, so the core tests need nothing else; the
# format tests run only where the ffmpeg program is installed.
[ $# -eq 1 ] || { echo "usage: run_tests.sh MEDIAtoVIRCON" >&2; exit 2; }
M=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
T=$(mktemp -d "${TMPDIR:-/tmp}/m2v.XXXXXX") || exit 2
trap 'rm -rf "$T"' EXIT
cd "$T" || exit 2
pass=0 fail=0
ok()  { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL: $*"; }
check() { name=$1; shift; if "$@" >log 2>&1; then ok; else bad "$name"; cat log; fi; }
deny()  { name=$1; shift; if "$@" >log 2>&1; then bad "$name (succeeded)"; else ok; fi; }
hex() { od -An -v -tx1 "$1" | tr -d ' \n'; }
is() { got=$(hex "$2"); if [ "$got" = "$3" ]; then ok; else bad "$1: $got"; fi; }
# helpers for what differs between systems: OpenBSD's head has no -c, and od
# pads its numbers with spaces (macOS, which adds a blank line) or zeros (OpenBSD)
first() { dd if="$1" bs="$2" count=1 2>/dev/null; }              # first N bytes of a file
zeros() { first /dev/zero "$1"; }                                # N zero bytes
size_of() { od -An -tu4 -j8 -N8 "$1" | awk 'NF { print $1 + 0 "x" $2 + 0; exit }'; }
V32VTEX=5633322d56544558
V32VSND=5633322d56534e44

# a 2x1 PPM: red, blue
printf 'P6\n2 1\n255\n\377\000\000\000\000\377' >p.ppm
check ppm "$M" p.ppm
is ppm-bytes p.vtex ${V32VTEX}0200000001000000ff0000ff0000ffff

# a mono 16-bit 44100 Hz WAV of two samples: both channels get each at full volume
printf 'RIFF\050\000\000\000WAVEfmt \020\000\000\000\001\000\001\000\104\254\000\000\210\130\001\000\002\000\020\000data\004\000\000\000\001\000\377\177' >m.wav
check wav "$M" m.wav
is wav-bytes m.vsnd ${V32VSND}0200000001000100ff7fff7f

cp p.ppm pic.dat
check content-detection "$M" -o a.vtex pic.dat
check forced "$M" -f pnm -o b.vtex pic.dat
check shortcut "$M" --ppm -o b.vtex pic.dat
deny wrong-format "$M" --png -o c.vtex p.ppm
deny wrong-sound "$M" -f wav -o c.vsnd p.ppm
printf 'nonsense' >junk.bin
deny unknown "$M" junk.bin
deny missing "$M" nothing.png
deny overwrite "$M" -f pnm -o p.ppm p.ppm
deny two-inputs-one-output "$M" -o z p.ppm m.wav
deny bad-rate "$M" -r 5 m.wav
printf 'P5\n1025 1\n255\n' >wide.pgm; zeros 1025 >>wide.pgm
deny too-wide "$M" wide.pgm
check fit "$M" --fit wide.pgm
printf 'P5\n1 1025\n255\n' >tall.pgm; zeros 1025 >>tall.pgm
deny too-tall "$M" tall.pgm
deny resize-too-big "$M" -s 1025x1 p.ppm
printf 'P5\n1024 1024\n255\n' >max.pgm; zeros 1048576 >>max.pgm
check largest "$M" max.pgm
# 16-bit samples keep the high byte; resizing a flat picture leaves it unchanged
printf 'P5\n1 1\n65535\n\022\377' >d.pgm
check deep "$M" d.pgm
is deep-bytes d.vtex ${V32VTEX}0100000001000000121212ff
# a camera's rotation (EXIF orientation 6) is applied: 8x4 comes out 4x8
if command -v ffmpeg >/dev/null 2>&1; then
    ffmpeg -loglevel error -f lavfi -i color=red:size=8x4 -frames:v 1 r.jpg
    { first r.jpg 2
      printf '\377\341\000\042Exif\000\000II\052\000\010\000\000\000\001\000\022\001\003\000\001\000\000\000\006\000\000\000\000\000\000\000'
      tail -c +3 r.jpg; } >rot.jpg
    check exif "$M" rot.jpg
    got=$(size_of rot.vtex)
    [ "$got" = 4x8 ] && ok || bad "exif-size: $got"
fi
check lanczos "$M" -s 2x1 -o l.vtex d.pgm
is lanczos-bytes l.vtex ${V32VTEX}0200000001000000121212ff121212ff
printf 'RIFF\044\000\000\000WAVEfmt \020\000\000\000\001\000\001\000\104\254\000\000\210\130\001\000\002\000\020\000data\000\000\000\000' >none.wav
deny empty-sound "$M" none.wav
# --bios: 1048576 samples fit, one more does not (8-bit mono; sizes in the header)
bioswav() {  # bioswav FILE RIFFSIZE DATASIZE(4 octal bytes) BYTES
    printf "RIFF$2WAVEfmt \\020\\000\\000\\000\\001\\000\\001\\000\\104\\254\\000\\000\\104\\254\\000\\000\\001\\000\\010\\000data$3" >"$1"
    zeros "$4" >>"$1"
}
bioswav fits.wav '\044\000\020\000' '\000\000\020\000' 1048576
bioswav over.wav '\046\000\020\000' '\001\000\020\000' 1048577
printf '\000' >>over.wav
check bios-fits "$M" --bios fits.wav
deny bios-over "$M" --bios over.wav
check no-bios "$M" over.wav
check bios-image "$M" --bios p.ppm
check resize "$M" -s 4x2 --filter point -o r.vtex p.ppm
[ "$(wc -c <r.vtex | tr -d ' ')" = 48 ] && ok || bad resize-size
check several "$M" p.ppm m.wav

# named after a format
if ln -s "$M" PPMtoVTEX 2>/dev/null; then
    check by-name ./PPMtoVTEX -o n.vtex pic.dat
    ln -s "$M" WAVtoVSND
    ln -s "$M" PPMtoVSND
    check by-name-wrong-ending ./PPMtoVSND -o n.vtex pic.dat
    deny by-name-wrong ./WAVtoVSND -o n.vsnd p.ppm
    check by-name-override ./WAVtoVSND -f auto -o n.vtex p.ppm
fi

if command -v ffmpeg >/dev/null 2>&1; then
    ffmpeg -loglevel error -f lavfi -i sine=duration=0.1 -ar 44100 -ac 2 s.wav
    for e in flac aiff au mp3 m4a; do
        ffmpeg -loglevel error -i s.wav t.$e 2>/dev/null || continue
        check "sound-$e" "$M" -o t.vsnd t.$e
    done
    for e in png jpg gif bmp tiff tga pcx webp; do
        ffmpeg -loglevel error -f lavfi -i color=red:size=6x4 -frames:v 1 t.$e 2>/dev/null || continue
        check "image-$e" "$M" -o t.vtex t.$e
        # opaque input must give opaque pixels
        a=$(od -An -tu1 -j19 -N1 t.vtex | tr -d ' ')
        [ "$a" = 255 ] && ok || bad "alpha-$e: $a"
    done
    ffmpeg -loglevel error -f lavfi -i testsrc=size=16x16:rate=5 -frames:v 3 a.gif
    check gif-frame "$M" --frame 2 -o f.vtex a.gif
    deny gif-no-frame "$M" --frame 3 -o f.vtex a.gif
    ffmpeg -loglevel error -f lavfi -i testsrc=size=64x64 -frames:v 1 whole.png
    first whole.png 200 >cut.png
    deny truncated "$M" -o c.vtex cut.png
    ffmpeg -loglevel error -i whole.png -frames:v 1 whole.tiff
    first whole.tiff 200 >cut.tiff
    deny truncated-tiff "$M" -o c.vtex cut.tiff
fi
echo "MEDIAtoVIRCON tests: $pass passed, $fail failed"
[ $fail -eq 0 ]
