#!/bin/sh
# Stage and zip Vulture for the Pandory DX (playbook 13). Usage: sh package.sh [--sdk DIR] [--deps DIR] [--out DIR] [--dist DIR]
set -e
HERE=$(cd "$(dirname "$0")" && pwd); SRC=$(cd "$HERE/../.." && pwd)
SDK=/opt/pandorydx; DEPS=$SRC/../deps/arm; OUT=$SRC/../build; DIST=$SRC/../dist
while [ $# -gt 0 ]; do case "$1" in --sdk) SDK=$2; shift 2;; --deps) DEPS=$2; shift 2;; --out) OUT=$2; shift 2;; --dist) DIST=$2; shift 2;; *) echo "unknown option $1" >&2; exit 2;; esac; done
T=$SDK/existing_toolchain_gcc_6.3.1_linaro/bin/arm-linux-gnueabihf; TREE=$OUT/tree
[ -x "$TREE/src/vulture-nethack" ] && [ -f "$TREE/dat/nhdat" ] || { echo "run build.sh first" >&2; exit 1; }
S=$OUT/stage/vulture; G=$S/pandory/vulture
rm -rf "$OUT/stage"; mkdir -p "$G/libs" "$S/roms_pandory/scripts" "$DIST"
cp "$TREE/src/vulture-nethack" "$G/"; cp "$TREE/src/vulture-nethack" "$OUT/vulture-nethack.unstripped"; $T-strip "$G/vulture-nethack"
cp "$TREE/dat/nhdat" "$TREE/dat/license" "$G/"
GD=$SRC/win/vulture/gamedata
cp "$GD/defaults.nh" "$G/"
for d in config tiles graphics sound music movie fonts manual; do cp -r "$GD/$d" "$G/$d"; done
rm -f "$G/config/jtp_snds.new"
# device defaults for the game's own configuration: 640x480 fullscreen (the user's own .vulture/vulture.conf still wins)
sed -e 's/^screen_xsize=.*/screen_xsize=640/' -e 's/^screen_ysize=.*/screen_ysize=480/' -e 's/^fullscreen=.*/fullscreen=1/' "$GD/config/vulture.conf" > "$G/config/vulture.conf"
# libraries the device lacks (playbook 19): sdl12-compat from the toolchain repo, and what the game links
cp "$SDK/precompiles_sdl1_with_gl4es/libSDL-1.2.so.0" "$G/libs/"
for l in libSDL_mixer-1.2.so.0 libSDL_ttf-2.0.so.0 libpng16.so.16 libvorbis.so.0 libvorbisfile.so.3 libogg.so.0; do cp "$DEPS/lib/shared/$l" "$G/libs/"; done
cp "$HERE/README.txt" "$G/"
mkdir -p "$G/licenses"
cp "$SRC/dat/license" "$G/LICENSE.txt"
cp "$SRC/win/vulture/vendor/theoraplay/LICENSE.txt" "$G/licenses/theoraplay-LICENSE.txt"
for p in sdl-mixer12:SDL_mixer sdl-ttf12:SDL_ttf libtheora:libtheora; do cp "$DEPS/../${p%%:*}/COPYING" "$G/licenses/${p##*:}-COPYING.txt"; done
cat > "$G/licenses/NOTICE.txt" <<'N'
This folder contains: NetHack 3.4.3 (NetHack General Public License, LICENSE.txt), the Vulture's Eye interface and its art, sound and music
(Vulture for NetHack - Community Edition 2.4, DarkArts Studios), theoraplay (zlib licence), sdl12-compat (zlib), SDL_mixer 1.2 and SDL_ttf 1.2 (zlib),
libtheora, libvorbis, libogg (BSD), libpng (libpng licence), zlib.
N
cp "$HERE/vulture.sh" "$S/roms_pandory/scripts/vulture.sh"
chmod 755 "$G/vulture-nethack" "$S/roms_pandory/scripts/vulture.sh"; chmod 644 "$G/libs/"*; 
rm -f "$DIST/vulture.zip"; (cd "$OUT/stage" && zip -r -X -q "$DIST/vulture.zip" vulture)
sh "$SDK/ports/.cache/audit_pkg.sh" "$DIST/vulture.zip"
