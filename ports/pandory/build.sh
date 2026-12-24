#!/bin/sh
# Cross-build Vulture for NetHack (CE 2.4) for the Pandory DX. Usage: sh build.sh [--sdk DIR] [--deps DIR] [--out DIR]
# Builds in a copy of the tree (the NetHack Makefiles work in the tree), with Linaro GCC 6.3.1 and the device's libraries.
# Tools that make the data files (makedefs, lev_comp, dgn_comp, dlb) are ARM programs and run under qemu-arm (binfmt).
set -e
HERE=$(cd "$(dirname "$0")" && pwd); SRC=$(cd "$HERE/../.." && pwd)
SDK=/opt/pandorydx; DEPS=""; OUT=""
while [ $# -gt 0 ]; do case "$1" in --sdk) SDK=$2; shift 2;; --deps) DEPS=$2; shift 2;; --out) OUT=$2; shift 2;; *) echo "unknown option $1" >&2; exit 2;; esac; done
[ -x "$SDK/existing_toolchain_gcc_6.3.1_linaro/bin/arm-linux-gnueabihf-gcc" ] || { echo "no toolchain in $SDK" >&2; exit 1; }
[ -n "$DEPS" ] || DEPS=$SRC/../deps/arm
[ -n "$OUT" ] || OUT=$SRC/../build
[ -f "$DEPS/lib/shared/libSDL_mixer-1.2.so.0" ] || { echo "dependencies missing in $DEPS (run ports/pandory/deps.sh)" >&2; exit 1; }
TCD=$SDK/existing_toolchain_gcc_6.3.1_linaro; TC=$TCD/bin/arm-linux-gnueabihf
export QEMU_LD_PREFIX=$TCD/arm-linux-gnueabihf/libc PANDORY_SDK=$SDK
ARCH="-mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard"
FT=$DEPS/../ft/include
INC="-I../include -I../win/vulture -I$DEPS/include -I$FT"
SC=$HERE/sdl-config
mkdir -p "$OUT"; TREE=$OUT/tree
rm -rf "$TREE"; mkdir -p "$TREE"; (cd "$SRC" && tar cf - --exclude=.git --exclude=ports .) | (cd "$TREE" && tar xf -)
(cd "$TREE" && sh sys/unix/setup.sh >/dev/null)
make -C "$TREE/src" CC="$TC-gcc $ARCH -I$DEPS/include" CXX="$TC-g++ $ARCH" LINK="$TC-gcc" SDL_CONFIG=$SC SDLMAIN= \
  CFLAGS="-O3 $INC \$(shell $SC --cflags)" VULTURECFLAGS="$ARCH -O3 -DVULTURE_PANDORY $INC -include algorithm -include string -include vector -include list -include utility -include sstream -include cstring -include map -include set" \
  LFLAGS="-L$DEPS/lib/shared -Wl,-rpath-link,$SDK/libraries_from_pandoradx -Wl,--allow-shlib-undefined" \
  WINVULTURELIB="\`$SC --libs\` -L$DEPS/lib -L$DEPS/lib/shared -L$SDK/libraries_from_pandoradx -lSDL_mixer -lSDL_ttf -lpng16 -lz -lvorbis -logg -ltheoradec -lpthread -lstdc++ -lm" \
  vulture-nethack
echo built "$TREE/src/vulture-nethack"
# data files: the tools are ARM programs (they write the host's own struct sizes, so they must be 32-bit) and run under qemu
UF="CC=\"$TC-gcc $ARCH\" CFLAGS=\"-O2 -I../include -I../win/vulture -DVULTURE_NETHACK\" LFLAGS= YACC=\"bison -y\" LEX=flex"
eval make -C "$TREE/util" $UF lev_comp dgn_comp recover dlb > "$OUT/logs-util.log" 2>&1 || { tail "$OUT/logs-util.log"; exit 1; }
(cd "$TREE/dat" && make all > "$OUT/logs-dat.log" 2>&1) || { tail "$OUT/logs-dat.log"; exit 1; }
# the data library (config.h defines DLB), same file list as the top Makefile's DATDLB
(cd "$TREE/dat" && ../util/dlb cf nhdat help hh cmdhelp history opthelp wizhelp dungeon \
   $(ls *.lev) data oracles options quest.dat rumors)
ls -la "$TREE/dat/nhdat"
