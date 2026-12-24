#!/bin/sh
# Host-native (PC) build of the same source, with the PC's SDL 1.2 (sdl12-compat), for the picture and button tests.
# Never for the device. Usage: sh build_host.sh [--out DIR] [--test]   (--test adds -DVULTURE_TEST: notes about what the pad filter did)
set -e
HERE=$(cd "$(dirname "$0")" && pwd); SRC=$(cd "$HERE/../../.." && pwd)
OUT=$SRC/../build-host; TEST=""
while [ $# -gt 0 ]; do case "$1" in --out) OUT=$2; shift 2;; --test) TEST="-DVULTURE_TEST"; shift;; *) echo "unknown option $1" >&2; exit 2;; esac; done
TREE=$OUT/tree; mkdir -p "$OUT"
rm -rf "$TREE"; mkdir -p "$TREE"; (cd "$SRC" && tar cf - --exclude=.git --exclude=ports .) | (cd "$TREE" && tar xf -)
# the repo holds the generated headers of the author's PC build; make them again here
(cd "$TREE" && sh sys/unix/setup.sh >/dev/null && rm -f include/onames.h include/pm.h include/vis_tab.h src/vis_tab.c src/monstr.c src/tile.c include/date.h)
CF="-std=gnu89 -w -O1 -g -fno-strict-aliasing -fcommon -I../include -I../win/vulture \$(shell sdl-config --cflags)"
CXXF="-O1 -g -w -std=gnu++11 -DVULTURE_PANDORY $TEST -I../include -I../win/vulture -include algorithm -include string -include vector -include list -include utility -include sstream -include cstring -include map -include set"
make -C "$TREE/src" CC="gcc -no-pie" CXX="g++ -no-pie" LINK="gcc -no-pie" SDLMAIN= CFLAGS="$CF" VULTURECFLAGS="$CXXF" LFLAGS= \
  WINVULTURELIB="\`sdl-config --libs\` -lSDL_mixer -lSDL_ttf -lpng -lz -lvorbis -logg -ltheoradec -lpthread -lstdc++ -lm" vulture-nethack
UF="CC=gcc CFLAGS=\"-std=gnu89 -w -O1 -fcommon -I../include -I../win/vulture -DVULTURE_NETHACK\" LFLAGS= YACC=\"bison -y\" LEX=flex"
eval make -C "$TREE/util" $UF lev_comp dgn_comp recover dlb > "$OUT/logs-util.log" 2>&1 || { tail "$OUT/logs-util.log"; exit 1; }
(cd "$TREE/dat" && make all > "$OUT/logs-dat.log" 2>&1) || { tail "$OUT/logs-dat.log"; exit 1; }
(cd "$TREE/dat" && ../util/dlb cf nhdat help hh cmdhelp history opthelp wizhelp dungeon $(ls *.lev) data oracles options quest.dat rumors)
echo "host build: $TREE/src/vulture-nethack"
