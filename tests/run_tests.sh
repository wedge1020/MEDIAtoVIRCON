#!/bin/sh
# usage: run_tests.sh PATH/TO/MEDIAtoVIRCON
# Inputs are written here byte by byte, so the core tests need nothing else; the
# format tests run only where the ffmpeg program is installed.  The music tests
# (MIDI and .tone) and the map tests (.tmx) need neither.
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
same() { [ "$(hex "$1")" = "$(hex "$2")" ]; }                     # cmp is not everywhere (MSYS2)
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

# music: MIDI -> .tone, .tone -> .vsnd and .wav (the V32SYNTH core; no FFmpeg involved)
# one quarter-note C4 at 120 BPM, 96 ticks to the quarter
printf 'MThd\000\000\000\006\000\000\000\001\000\140MTrk\000\000\000\024\000\377\121\003\007\241\040\000\220\074\144\140\200\074\000\000\377\057\000' >n.mid
check midi "$M" n.mid
grep -q '^tempo 120$' n.tone && grep -q '^song main loop$' n.tone && grep -q '@lead v12 o4 c4 r2\.' n.tone \
    && ok || { bad midi-text; cat n.tone; }
cp n.mid n.dat
check midi-content "$M" --to tone -o m.tone n.dat
tail -n +2 n.tone >a.txt; tail -n +2 m.tone >b.txt; same a.txt b.txt && ok || bad midi-content-same
# 120 BPM, and 60 in the middle of the note
printf 'MThd\000\000\000\006\000\000\000\001\000\140MTrk\000\000\000\032\000\377\121\003\007\241\040\000\220\074\144\140\377\121\003\017\102\100\140\200\074\000\000\377\057\000' >t.mid
check midi-tempo "$M" t.mid
grep -q '^tempo 120$' t.tone && grep -q 'c4& t60 c4 ' t.tone && ok || { bad midi-tempo-text; cat t.tone; }
check midi-grid "$M" --grid 4 --voices 1 -o g.tone n.mid
# the same tune for large (channels 1, 10) and small synthesizers (13, 16), the flute set in another track
printf 'MThd\000\000\000\006\000\001\000\002\000\140MTrk\000\000\000\007\000\300\111\000\377\057\000' >d.mid
printf 'MTrk\000\000\000\044\000\220\074\144\000\231\044\144\000\234\074\144\000\237\044\144\140\200\074\000\000\211\044\000\000\214\074\000\000\217\044\000\000\377\057\000' >>d.mid
check midi-double "$M" d.mid
grep -q ': 2 of 2 notes, 2 lines' d.tone && grep -q '^# channels 13-16 are left out (2 notes)' d.tone && grep -q '1: @flute v12 o4 c4' d.tone \
    && grep -q '2: @kick' d.tone && ok || { bad midi-double-text; cat d.tone; }
printf 'tempo 150\ninstrument beep wave=square vol=0.5 adsr=0,4,0.5,4\nsong tune\n1: @beep o4 l4 c e g\nend\nsfx ding\n1: @beep o6 l16 c e\nend\n' >s.tone
check tone "$M" s.tone
first s.vsnd 12 >h.bin; is tone-header h.bin ${V32VSND}34da0000
check tone-sfx-wav "$M" --song ding -o d.wav s.tone
first d.wav 44 >h.bin; is wav-header h.bin 52494646e4b7000057415645666d7420100000000100020044ac000010b102000400100064617461c0b70000
[ "$(wc -c <d.wav | tr -d ' ')" = 47084 ] && ok || bad wav-size
check midi-play "$M" --to vsnd -o direct.vsnd n.mid
check tone-play "$M" -o viatone.vsnd n.tone
same direct.vsnd viatone.vsnd && ok || bad midi-play-same
check loops "$M" --loops 2 -o l2.vsnd n.tone
[ "$(wc -c <l2.vsnd)" -eq $(( ($(wc -c <viatone.vsnd) - 12) * 2 + 12 )) ] && ok || bad loops-size
deny tone-to-tone "$M" --to tone -o x.tone s.tone
deny no-song "$M" --song nothing s.tone
deny bad-grid "$M" --grid 3 n.mid
deny bad-voices "$M" --voices 9 n.mid
deny bad-loops "$M" --loops 0 s.tone
printf 'tempo 120\ninstrument a wave=bogus\n' >bad.tone
deny bad-tone "$M" bad.tone
printf 'MThd\000\000\000\006\000\000\000\001\000\140' >empty.mid
deny no-notes "$M" empty.mid
[ ! -e empty.tone ] && ok || bad no-notes-leftover
deny too-long-bios "$M" --bios --loops 30 -o big.vsnd n.tone
check identify-music "$M" --identify n.mid s.tone
grep -q 'n.mid: mid music' log && grep -q 's.tone: tone music' log && ok || bad identify-music-text

# no clicks: notes over notes, their volumes and their ends move a sine by no more than its own slope
# (three stored samples a step at this pitch: 471)
printf 'tempo 150\ninstrument p wave=sine vol=0.8 adsr=0,3,0.3,2\nsong tune\n1: @p o4 l16 c v7 e v15 g v3 c v15 r c\nend\n' >k.tone
check no-clicks "$M" -o k.wav k.tone
j=$(od -An -v -td2 -j44 k.wav | tr -s ' ' '\n' | awk 'NF { if (n++ % 2) next; d = $1 - p; if (d < 0) d = -d; if (d > m) m = d; p = $1 } END { print m + 0 }')
[ "$j" -gt 100 ] && [ "$j" -lt 480 ] && ok || bad "no-clicks: a jump of $j"

# --fade and --peak.  s.tone's song does not loop, so --fade leaves it alone
check fade-oneshot "$M" --fade 2 -o f1.wav s.tone
"$M" -o f0.wav s.tone >log 2>&1; same f0.wav f1.wav && ok || bad fade-oneshot-same
# n.tone is one pass of 88200 samples; 1 s of fade adds 44100, and the last is silent
check fade-loop "$M" --fade 1 -o f.wav n.tone
[ "$(wc -c <f.wav | tr -d ' ')" = $((44 + 132300 * 4)) ] && ok || bad fade-size
tail -c 4 f.wav >h.bin; is fade-ends-silent h.bin 00000000
# a fade longer than the loop goes round it more than once
check fade-long "$M" --fade 5 -o f5.wav n.tone
[ "$(wc -c <f5.wav | tr -d ' ')" = $((44 + 308700 * 4)) ] && ok || bad fade-long-size
check peak "$M" --peak 0 -o pk.wav s.tone
od -An -v -td2 -j44 pk.wav | tr -s ' ' '\n' | grep -qE '^-?32767$' && ok || bad peak-level
"$M" --peak off -o po.wav s.tone >log 2>&1; same po.wav f0.wav && ok || bad peak-off-same
deny bad-fade "$M" --fade 61 s.tone
deny bad-peak "$M" --peak 1 s.tone

# MP3: only where this FFmpeg can encode it
if "$M" -o x.mp3 n.tone >log 2>&1; then
    ok
    first x.mp3 3 >h.bin; is mp3-id3 h.bin 494433
    grep -q main x.mp3 && ok || bad mp3-title
    check mp3-to "$M" --to mp3 s.tone
    [ -s s.mp3 ] && ok || bad mp3-to-made
    check mp3-midi "$M" --title "A Tune" -o mid.mp3 n.mid
    grep -q 'A Tune' mid.mp3 && ok || bad mp3-given-title
    deny mp3-nowhere "$M" -o no/such/dir.mp3 n.tone
    if command -v ffprobe >/dev/null 2>&1; then
        # 2 s of song and 8 s of fade
        got=$(ffprobe -v error -show_entries format=duration -of csv=p=0 x.mp3 | awk '{ print ($1 > 9.9 && $1 < 10.1) }')
        [ "$got" = 1 ] && ok || bad mp3-duration
    fi
    if ln -s "$M" TONEtoMP3 2>/dev/null; then
        cp s.tone named.tone
        check by-name-mp3 ./TONEtoMP3 named.tone
        [ -s named.mp3 ] && ok || bad by-name-mp3-made
    fi
elif grep -q 'no MP3 encoder' log; then
    echo "(MP3 tests skipped: this FFmpeg has no MP3 encoder)"
else
    bad mp3; cat log
fi

# named after a format
if ln -s "$M" PPMtoVTEX 2>/dev/null; then
    check by-name ./PPMtoVTEX -o n.vtex pic.dat
    ln -s "$M" WAVtoVSND
    ln -s "$M" PPMtoVSND
    check by-name-wrong-ending ./PPMtoVSND -o n.vtex pic.dat
    deny by-name-wrong ./WAVtoVSND -o n.vsnd p.ppm
    check by-name-override ./WAVtoVSND -f auto -o n.vtex p.ppm
    ln -s "$M" MIDtoVSND
    ln -s "$M" TONEtoWAV
    check by-name-music ./MIDtoVSND -o a.dat n.mid
    first a.dat 8 >h.bin; is by-name-music-vsnd h.bin 5633322d56534e44
    cp s.tone byname.tone   # not s.tone: the FFmpeg tests below write s.wav
    check by-name-wav ./TONEtoWAV byname.tone
    [ -e byname.wav ] && ok || bad by-name-wav-made
fi

# maps: a 2x2 Tiled map, a CSV layer and a Base64 zlib one, with firstgid 1 (no FFmpeg involved)
cat >lv.tmx <<'XML'
<?xml version="1.0" encoding="UTF-8"?>
<map width="2" height="2" tilewidth="16" tileheight="16" infinite="0">
 <tileset firstgid="1" source="t.tsx"/>
 <layer name="Ground" width="2" height="2"><data encoding="csv">
1,2,
0,300
</data></layer>
 <layer name="Walls" width="2" height="2"><data encoding="base64" compression="zlib">eJwFwYENAAAAAaCM/29WUAzBAQBYAAk=</data></layer>
</map>
XML
GROUND=0000000001000000000000002b010000
WALLS=00000000020000000300000000000000
mkdir maps one
check map-folder "$M" lv.tmx -o maps
is map-csv maps/Ground.vmap $GROUND
is map-zlib maps/Walls.vmap $WALLS
check map-beside "$M" lv.tmx
same Walls.vmap maps/Walls.vmap && ok || bad map-beside-same
check map-layer-file "$M" --layer Walls -o w.vmap lv.tmx
is map-layer-file-bytes w.vmap $WALLS
check map-layer-folder "$M" --layer Walls lv.tmx -o one
[ -e one/Walls.vmap ] && [ ! -e one/Ground.vmap ] && ok || bad map-layer-only
check map-forced "$M" -f tmx -o maps lv.tmx
check identify-map "$M" --identify lv.tmx
grep -q 'lv.tmx: tmx map' log && ok || bad identify-map-text
deny map-which-layer "$M" -o x.vmap lv.tmx
grep -q '"Ground", "Walls"' log && ok || bad map-which-layer-text
deny map-no-layer "$M" --layer Water lv.tmx -o maps
grep -q 'has no layer "Water"; it has "Ground", "Walls"' log && ok || bad map-no-layer-text
deny map-missing "$M" nothing.tmx -o maps
deny map-no-folder "$M" lv.tmx -o nowhere
printf '<map width="2" height="2"><layer name="a"><data encoding="csv">1,2</data></layer></map>\n' >short.tmx
deny map-damaged "$M" short.tmx -o maps
[ ! -e maps/a.vmap ] && ok || bad map-damaged-leftover
cp lv.tmx lv2.tmx
deny map-same-names "$M" lv.tmx lv2.tmx -o maps
printf '<map width="1" height="1"><layer name="other"><data encoding="csv">2147483650</data></layer></map>\n' >fl.tmx
mkdir two
check map-several "$M" lv.tmx fl.tmx -o two
[ -e two/Ground.vmap ] && [ -e two/other.vmap ] && ok || bad map-several-made
grep -q 'flip marks dropped; 1 tile' log && ok || bad map-flip-warning
is map-flip two/other.vmap 01000000
if ln -s "$M" TMXtoVMAP 2>/dev/null; then
    check by-name-map ./TMXtoVMAP lv.tmx -o maps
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
