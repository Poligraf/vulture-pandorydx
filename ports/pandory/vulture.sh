#!/bin/sh
# Vulture for NetHack (Community Edition 2.4) launcher for Pandory DX. Lives in <card>/roms_pandory/scripts/; the game is in <card>/pandory/vulture/.
# It starts the game, makes sound work (internal card), keeps the shipped SDL 1.2 libraries first and writes vulture.log in the game folder.
BIN_NAME="vulture-nethack"
GAME_DIR=""
for DIR in \
    "/media/usb0/pandory/vulture" \
    "/media/sdcard/pandory/vulture" \
    "/mnt/sdcard/pandory/vulture" \
    "/media/mmcblk1p1/pandory/vulture"
do
    if [ -x "${DIR}/${BIN_NAME}" ]; then GAME_DIR="$DIR"; break; fi
done
if [ -z "$GAME_DIR" ]; then echo "ERROR: Could not find ${BIN_NAME}" >&2; exit 1; fi
cd "$GAME_DIR" || exit 1
for GOV in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
    echo performance > "$GOV" 2>/dev/null
done
LOG="${GAME_DIR}/vulture.log"
echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null)" > "$LOG"
echo "stack limit: $(ulimit -s), $(grep -E 'MemAvailable|MemFree' /proc/meminfo 2>/dev/null | head -1)" >> "$LOG"
# Sound (CLAUDE.md 8.1): the box's stock sound setup, then the stock card. SDL's "default" can be busy.
[ -x /usr/bin/av_config_hp.sh ] && /usr/bin/av_config_hp.sh --set-playback internal >/dev/null 2>&1
amixer cset name='Playback Path' 'HP' >/dev/null 2>&1
AUDIODEV=internal; export AUDIODEV
HOLD=""; for P in $(fuser /dev/snd/pcmC*p 2>/dev/null); do case "$P" in *[!0-9]*) continue;; esac; HOLD="$HOLD $P($(cat /proc/$P/comm 2>/dev/null))"; done   # BusyBox fuser: no -v
echo "audio: /tmp/alsa_device.cfg = $(cat /tmp/alsa_device.cfg 2>/dev/null), AUDIODEV=$AUDIODEV, card held by:${HOLD:- nobody}" >> "$LOG"
echo "volume: mixer at $(amixer cget name='Master Playback Volume' 2>/dev/null | sed -n 's/.*: values=//p')" >> "$LOG"
# SDL 1.2 on the device: the shipped sdl12-compat and the other libraries in libs/ must win (playbook 19.4)
export LD_LIBRARY_PATH="$GAME_DIR/libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export SDL_VIDEODRIVER=kmsdrm
# files the game needs in its playground (the game folder)
mkdir -p "$GAME_DIR/save" 2>/dev/null
for F in perm record logfile; do [ -e "$GAME_DIR/$F" ] || : > "$GAME_DIR/$F"; done
# the hero's name: the first line of the file "playername" in the game folder, else Wanderer (the cabinet has no keyboard to ask with)
NAME=$(head -n 1 "$GAME_DIR/playername" 2>/dev/null | tr -cd 'A-Za-z0-9_-' | cut -c1-30)
[ -n "$NAME" ] || NAME=Wanderer
# an empty file named "nointro" in the game folder skips the studio movie
VULTURE_INTRO=1; [ -e "$GAME_DIR/nointro" ] && VULTURE_INTRO=0
export VULTURE_INTRO
# VULTURE_PAD=on|off|auto: cabinet arrows and buttons as a mouse. auto = on at the start; a typed keyboard key (not a cabinet button) turns it off.
# export VULTURE_PAD=on
# VULTURE_PROFILE=1 logs how long the screen updates take (every 120). Remove the # to log it.
VULTURE_PROFILE=1; export VULTURE_PROFILE
# export SDL12COMPAT_DEBUG_LOGGING=1      # sdl12-compat log lines in the log
echo "player: $NAME, intro: $VULTURE_INTRO" >> "$LOG"
set -- ./"$BIN_NAME" -u "$NAME" "$@"
HOME="$GAME_DIR" NETHACKDIR="$GAME_DIR" \
    "$@" >> "$LOG" 2>&1
EXIT_CODE=$?
echo "${BIN_NAME} exit code: $EXIT_CODE (128 + n: killed by signal n)" >> "$LOG"
unset BIN_NAME GAME_DIR DIR GOV LOG HOLD P F NAME
exit "$EXIT_CODE"
