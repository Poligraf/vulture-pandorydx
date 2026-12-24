#!/bin/sh
# Run the host test binary in a scratch game folder.  Usage: run_host.sh <workdir> "<VULTURE_TEST_KEYS>" [seconds] [extra env...]
# Output (the game's stderr) goes to <workdir>/out.log; exit code is printed as "exit N".
HERE=$(cd "$(dirname "$0")" && pwd); SRC=$(cd "$HERE/../../.." && pwd)
TREE=$SRC/../build-host/tree; W=$1; KEYS=$2; SECS=${3:-60}; shift 3 2>/dev/null
rm -rf "$W"; mkdir -p "$W/save" "$W/home/.vulture"
for d in config tiles graphics sound music movie fonts manual; do ln -s "$SRC/win/vulture/gamedata/$d" "$W/$d"; done
cp "$TREE/dat/nhdat" "$SRC/win/vulture/gamedata/defaults.nh" "$W/"
sed -e 's/^screen_xsize=.*/screen_xsize=640/' -e 's/^screen_ysize=.*/screen_ysize=480/' -e 's/^play_music=.*/play_music=0/' "$SRC/win/vulture/gamedata/config/vulture.conf" > "$W/home/.vulture/vulture.conf"
printf "OPTIONS=windowtype:vulture\nOPTIONS=role:Valkyrie,race:human,gender:female,align:neutral,!autopickup,number_pad\n" > "$W/home/.nethackrc"
: > "$W/perm"; : > "$W/record"; : > "$W/logfile"
cd "$W" || exit 1
env SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy VULTURE_INTRO=0 VULTURE_PAD=on \
    HOME="$W/home" NETHACKDIR="$W" \
    VULTURE_TEST_KEYS="$KEYS" "$@" timeout "$SECS" "$TREE/src/vulture-nethack" -u Tester > out.log 2>&1
echo "exit $?"
