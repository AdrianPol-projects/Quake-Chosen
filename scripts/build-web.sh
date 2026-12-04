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

# ---- Quake II (Yamagi; game and renderer as WebAssembly side modules, web/q2-emscripten.cmake) ----
Q2OPT="-G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_PROJECT_INCLUDE=$ROOT/web/q2-emscripten.cmake"
emcmake cmake -S quake2 -B build/q2web $Q2OPT -DSDL3_SUPPORT=OFF -DCURL_SUPPORT=OFF -DOPENAL_SUPPORT=OFF     -DGL1_RENDERER=OFF -DGL3_RENDERER=OFF -DGLES3_RENDERER=OFF -DSOFT_RENDERER=ON
cmake --build build/q2web --target quake2 game ref_soft
emcmake cmake -S quake2-3zb2 -B build/3zb2web $Q2OPT
cmake --build build/3zb2web
Q2=build/q2web/release
mkdir -p build/q2extra
cp "$(find build/3zb2web -name game.so | head -1)" build/q2extra/3zb2-game.so
JS=build/quake2.js
cp web/quake2.js "$JS"
# the bot game and its files (3zb2: assets.zip, routes in chdtm/chctf) next to the page, one by one
(cd build/q2extra && unzip -q -o "$ROOT/quake2-3zb2/misc/assets.zip")
LIST="{ url: '3zb2-game.so', path: '/quake2/3zb2/game.so' }"
for f in $(cd build/q2extra && find 3zb2 -type f ! -path "* *") $(cd quake2-3zb2/misc && find chdtm chctf -type f) 3ZBMaps.lst; do
    case "$f" in 3zb2/*) src=build/q2extra/$f; dst=${f#3zb2/};; *) src=quake2-3zb2/misc/$f; dst=$f;; esac
    flat=3zb2-$(echo "$dst" | tr '/' '-')
    cp "$src" "build/q2extra/$flat"
    LIST="$LIST, { url: '$flat', path: '/quake2/3zb2/$dst' }"
done
echo "window.CHOSEN_GAME.extra = window.CHOSEN_GAME.extra.concat([$LIST]);" >> "$JS"
sh common/web/build-site.sh "$OUT/quake2" "$JS" "$VERSION" -     "$Q2/quake2.js" "$Q2/quake2.wasm" "$Q2/ref_soft.so" "$Q2/baseq2/game.so" build/q2extra/3zb2-*

# ---- the page that picks the game, and the zip ----
cp web/index.html "$OUT/index.html"
ZIP=$ROOT/QuakeChosen-$VERSION-web.zip
rm -f "$ZIP"
(cd "$OUT" && zip -q -r -9 "$ZIP" .)
echo "web: $ZIP"
