#!/bin/sh
# Builds Quake 1 (QuakeSpasm), Quake 2 (Yamagi Quake II + the 3ZB2 bots) and Quake 3 (ioquake3) of
# Quake Chosen into out/QuakeChosen/{quake1,quake2,quake3}.
#   Linux:            scripts/build.sh
#   Windows (MSYS2 UCRT64 shell): scripts/build.sh windows   (copies the DLLs the programs need)
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd)
OUT=$ROOT/out/QuakeChosen
WIN=$1
rm -rf "$OUT"
mkdir -p "$OUT/quake1" "$OUT/quake2/3zb2" "$OUT/quake3"
JOBS=${JOBS:-4}
GEN="-G Ninja -DCMAKE_POLICY_VERSION_MINIMUM=3.5"  # 3ZB2 still asks for an old CMake

# ---- Quake 1 ----
cd "$ROOT/quake1/Quake"
if [ "$WIN" = windows ]; then
    make -j"$JOBS" -f Makefile.w64 USE_SDL2=1 CC=gcc CXX=g++
    cp quakespasm.exe ../Windows/SDL2/lib64/SDL2.dll "$OUT/quake1/"
    cp ../Windows/codecs/x64/*.dll "$OUT/quake1/" 2>/dev/null || true
else
    make -j"$JOBS" USE_SDL2=1 USE_CODEC_FLAC=0 USE_CODEC_OPUS=0 USE_CODEC_MIKMOD=0 USE_CODEC_XMP=0 USE_CODEC_UMX=0
    cp quakespasm "$OUT/quake1/"
fi
cp quakespasm.pak "$OUT/quake1/" 2>/dev/null || true
cp ../Quakespasm.txt ../LICENSE.txt "$OUT/quake1/"

# ---- Quake 2 ----
cd "$ROOT"
cmake -S quake2 -B build/quake2 $GEN -DCMAKE_BUILD_TYPE=Release -DSDL3_SUPPORT=OFF
cmake --build build/quake2
cp -r build/quake2/release/. "$OUT/quake2/"
cmake -S quake2-3zb2 -B build/3zb2 $GEN -DCMAKE_BUILD_TYPE=Release
cmake --build build/3zb2
find build/3zb2 -maxdepth 2 \( -name "game.so" -o -name "game.dll" \) -exec cp {} "$OUT/quake2/3zb2/" \;
# the bots' route files and settings
(cd "$OUT/quake2" && unzip -q -o "$ROOT/quake2-3zb2/misc/assets.zip")
cp -r quake2-3zb2/misc/chdtm quake2-3zb2/misc/chctf quake2-3zb2/misc/3ZBMaps.lst "$OUT/quake2/3zb2/"
cp quake2/LICENSE "$OUT/quake2/LICENSE-yquake2.txt"
cp quake2-3zb2/LICENSE "$OUT/quake2/3zb2/LICENSE-3zb2.txt"

# ---- Quake 3 ----
cmake -S quake3 -B build/quake3 $GEN -DCMAKE_BUILD_TYPE=Release
cmake --build build/quake3
cp -r build/quake3/Release/. "$OUT/quake3/"
# the menus with ONLINE: vm/ui.qvm in a pk3 that loads after Quake III's own
QVM=$(find build/quake3 -path "*baseq3/vm/ui.qvm" | head -1)
mkdir -p "$OUT/quake3/baseq3"
(cd "$(dirname "$QVM")/.." && zip -q "$OUT/quake3/baseq3/zz-quake3-chosen-ui.pk3" vm/ui.qvm)
rm -rf "$OUT/quake3/baseq3/vm"
cp quake3/COPYING.txt "$OUT/quake3/"

# ---- Windows: the DLLs from MSYS2 the programs use ----
if [ "$WIN" = windows ]; then
    for exe in "$OUT"/quake2/*.exe "$OUT"/quake2/*.dll "$OUT"/quake2/baseq2/*.dll "$OUT"/quake2/3zb2/*.dll "$OUT"/quake3/*.exe "$OUT"/quake1/*.exe; do
        [ -f "$exe" ] || continue
        ldd "$exe" | awk '/\/ucrt64\// { print $3 }' | while read -r dll; do
            cp -n "$dll" "$(dirname "$exe")/" 2>/dev/null || true
        done
    done
    # the game libraries' DLLs belong next to the programs
    for d in "$OUT"/quake2/baseq2 "$OUT"/quake2/3zb2; do
        for dll in "$d"/*.dll; do
            case "$(basename "$dll")" in game.dll) ;; *) mv -f "$dll" "$OUT/quake2/" 2>/dev/null || true ;; esac
        done
    done
fi

cp "$ROOT/README.md" "$OUT/README.md"
echo "built: $OUT"
