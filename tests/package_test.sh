#!/bin/sh
# usage: package_test.sh PACKAGE_DIR VERSION
# The release zip, unpacked into PACKAGE_DIR, as a user would have it: the program runs from there, names its
# version, and so does every format-named alias that the zip carries (symbolic links, or copies on Windows).
# The same sources' tests/run_tests.sh is run against the packaged program by the release workflow.
[ $# -eq 2 ] || { echo "usage: package_test.sh PACKAGE_DIR VERSION" >&2; exit 2; }
P=$(cd "$1" && pwd) || exit 2
V=$2
if [ -f "$P/MEDIAtoVIRCON.exe" ]; then X=.exe; else X=; fi
T=$(mktemp -d "${TMPDIR:-/tmp}/m2vpkg.XXXXXX") || exit 2
trap 'rm -rf "$T"' EXIT
pass=0 fail=0
ok()  { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL: $*"; }
there() { if [ -f "$P/$1" ]; then ok; else bad "missing from the package: $1"; fi; }

for f in MEDIAtoVIRCON$X LICENSE docs/MEDIAtoVIRCON/README.md docs/MEDIAtoVIRCON/README.es.md docs/MEDIAtoVIRCON/README.fr.md \
         docs/MEDIAtoVIRCON/CHANGES.md docs/MEDIAtoVIRCON/man/man1/MEDIAtoVIRCON.1 docs/MEDIAtoVIRCON/man/es/man1/MEDIAtoVIRCON.1 \
         docs/MEDIAtoVIRCON/man/fr/man1/MEDIAtoVIRCON.1; do
    there "$f"
done
for a in PNGtoVTEX JPGtoVTEX JPEGtoVTEX GIFtoVTEX BMPtoVTEX TGAtoVTEX WAVtoVSND MP3toVSND OGGtoVSND FLACtoVSND M4AtoVSND MIDtoTONE MIDtoVSND TONEtoVSND TONEtoWAV TONEtoMP3 TMXtoVMAP; do
    there "$a$X"
done

out=$("$P/MEDIAtoVIRCON$X" --version 2>&1)
case "$out" in
    "MEDIAtoVIRCON $V"*) ok ;;
    *) bad "--version: wanted a first line 'MEDIAtoVIRCON $V', got: $out" ;;
esac

# a 2x1 PNG (red, blue), written byte by byte: the program and its alias give the same texture
cd "$T" || exit 2
printf '\211PNG\015\012\032\012\000\000\000\015IHDR\000\000\000\002\000\000\000\001\010\006\000\000\000\364\042\177\212\000\000\000\016IDATx\234c\370\317\300\000B\377\001\017\371\003\375\205\021\231v\000\000\000\000IEND\256B`\202' >two.png
"$P/MEDIAtoVIRCON$X" -o a.vtex two.png >log 2>&1 && ok || { bad "MEDIAtoVIRCON two.png"; cat log; }
"$P/PNGtoVTEX$X" -o b.vtex two.png >log 2>&1 && ok || { bad "PNGtoVTEX two.png"; cat log; }
if cmp -s a.vtex b.vtex; then ok; else bad "PNGtoVTEX and MEDIAtoVIRCON wrote different textures"; fi
got=$(od -An -v -tx1 a.vtex | tr -d ' \n')
want=5633322d565445580200000001000000ff0000ff0000ffff
[ "$got" = "$want" ] && ok || bad "the texture is $got, wanted $want"
"$P/MEDIAtoVIRCON$X" --list-formats >log 2>&1 && grep -qi png log && ok || bad "--list-formats does not list PNG"

echo "package tests: $pass passed, $fail failed"
[ $fail -eq 0 ]
