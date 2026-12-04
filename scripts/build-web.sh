#!/bin/sh
# Builds the web version (Quake and Quake III Arena in the browser) into out/web and
# QuakeChosen-<version>-web.zip, the download the relay serves at /play/. Needs the Emscripten SDK
# (emcc, emcmake on the PATH), cmake, ninja, git, zip.
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd)
VERSION=$(sed -n 's/#define CHOSEN_VERSION "\(.*\)"/\1/p' quake3/code/client/cl_chosen.c)
OUT=$ROOT/out/web
rm -rf "$OUT"
mkdir -p "$OUT"

# ---- Quake III Arena (ioquake3's own web build) ----
emcmake cmake -S quake3 -B build/q3web -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build/q3web
Q3=build/q3web/Release
QVM=$(find build/q3web -path "*baseq3/vm/ui.qvm" | head -1)
(cd "$(dirname "$QVM")/.." && zip -q "$ROOT/build/zz-quake3-chosen-ui.pk3" vm/ui.qvm)
sh common/web/build-site.sh "$OUT/quake3" web/quake3.js "$VERSION" - \
    "$Q3/ioquake3.js" "$Q3/ioquake3.wasm" build/zz-quake3-chosen-ui.pk3

# ---- Quake (QuakeSpasm with gl4es on WebGL) ----
GL4ES=$ROOT/build/gl4es
if [ ! -f "$GL4ES/lib/libGL.a" ]; then
    rm -rf "$GL4ES"
    git clone -q https://github.com/ptitSeb/gl4es.git "$GL4ES"
    git -C "$GL4ES" checkout -q ec16bedd8819c475326f4f1a3063772c6d986e06
    emcmake cmake -S "$GL4ES" -B "$GL4ES/build" -DCMAKE_BUILD_TYPE=Release -DNOX11=ON -DNOEGL=ON -DSTATICLIB=ON \
        -DCMAKE_POLICY_VERSION_MINIMUM=3.5
    cmake --build "$GL4ES/build" -j4
fi
make -C quake1/Quake -f Makefile.emscripten -j4 CC=emcc GL4ES="$GL4ES"
sh common/web/build-site.sh "$OUT/quake1" web/quake1.js "$VERSION" - \
    quake1/Quake/quakespasm.js quake1/Quake/quakespasm.wasm quake1/Quake/quakespasm.pak

# ---- the page that picks the game, and the zip ----
cp web/index.html "$OUT/index.html"
ZIP=$ROOT/QuakeChosen-$VERSION-web.zip
rm -f "$ZIP"
(cd "$OUT" && zip -q -r -9 "$ZIP" .)
echo "web: $ZIP"
