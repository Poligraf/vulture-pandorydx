#!/bin/sh
# A and B (and every other key) must not do anything else with a USB keyboard, and in pad mode must be only mouse buttons.
# Host test, needs  sh build_host.sh --test.  Usage: sh keyboard_test.sh [workdir]
HERE=$(cd "$(dirname "$0")" && pwd); W=${1:-${TMPDIR:-/tmp}/vulture-keyboard}; FAILS=0
chk() { if [ "$2" = ok ]; then echo "PASS: $1"; else echo "FAIL: $1"; FAILS=$((FAILS+1)); fi; }
# start the game with the keyboard (clicks only to get past the two start-up windows), then press a, b, a with the pointer on the hero
KEYS_ON="250:w:button_y;254:d:a;256:u:a;260:g:hero;10:w:button_c;14:d:a;16:u:a;60:w:hero;70:d:a;72:u:a;100:d:b;102:u:b;140:x:5"
KEYS_OFF="250:d:y;252:u:y;260:g:hero;10:d:esc;12:u:esc;60:d:a;62:u:a;100:d:esc;102:u:esc;110:d:b;112:u:b;140:x:5"
# pad OFF: the same keys are the keyboard's own. 'a' (apply) asks what to apply, and no mouse button is ever sent after the start-up clicks.
sh "$HERE/run_host.sh" "$W/off" "$KEYS_OFF" 120 VULTURE_PAD=off > /dev/null
L=$W/off/out.log
chk "pad off: 'a' reaches the game (the apply message appears)" $(grep -qE "(do you want to use or apply|have anything to use or apply)" "$L" && echo ok)
chk "pad off: no mouse button is made from a key" $(grep -q "^TEST: button" "$L" || echo ok)
chk "pad off: no key is used up" $(grep -q "^TEST: used" "$L" || echo ok)
# pad ON: the same keys are mouse buttons only; the game never sees an 'a' or 'b' key
sh "$HERE/run_host.sh" "$W/on" "$KEYS_ON" 120 VULTURE_PAD=on > /dev/null
L=$W/on/out.log
chk "pad on: A and B make mouse buttons" $(grep -q "^TEST: button down 1" "$L" && grep -q "^TEST: button down 3" "$L" && echo ok)
chk "pad on: the game never asks what to apply (no 'a' key reached it)" $(grep -qE "(do you want to use or apply|have anything to use or apply)" "$L" || echo ok)
# keyboard mode: Start held + D still leaves the game (asks "Save and quit?", A... here the keyboard answers y)
RC=$(sh "$HERE/run_host.sh" "$W/q" "250:d:y;252:u:y;260:g:hero;10:d:esc;12:u:esc;40:d:1;42:d:d;44:u:d;46:u:1;80:d:y;82:u:y;300:x:9" 120 VULTURE_PAD=off | sed 's/exit //')
chk "pad off: Start + D asks to quit and the game leaves with code 0 (got $RC)" $([ "$RC" = 0 ] && grep -q "question open: Save and quit" "$W/q/out.log" && echo ok)
[ "$FAILS" -eq 0 ] && echo "KEYBOARD TEST OK" || echo "KEYBOARD TEST FAILED ($FAILS)"
exit $((FAILS>0))
