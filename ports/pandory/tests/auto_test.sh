#!/bin/sh
# VULTURE_PAD=auto, as the launcher runs it: with nothing typed the cabinet buttons work as a mouse at once (the first A click answers the
# first question), and the first keyboard key that is no cabinet button hands the keys to the game.  MUTANT=8 (auto starts off) must FAIL.
HERE=$(cd "$(dirname "$0")" && pwd); W=${1:-${TMPDIR:-/tmp}/vulture-auto}; FAILS=0
chk() { if [ "$2" = ok ]; then echo "PASS: $1"; else echo "FAIL: $1"; FAILS=$((FAILS+1)); fi; }
K="250:w:button_y;254:d:a;256:u:a;260:g:hero;10:w:button_c;14:d:a;16:u:a"
K="$K;40:m:pad1;42:d:right;56:u:right;60:m:pad2"                  # an arrow: the pointer moves, the hero does not
K="$K;80:m:typed;82:d:g;84:u:g;86:d:esc;88:u:esc"                   # a person types a letter that is no cabinet button
K="$K;100:m:pad3;102:d:down;130:u:down;132:d:left;160:u:left;180:m:end;190:x:0"   # now the arrows are the game's own: the hero walks
sh "$HERE/run_host.sh" "$W" "$K" 120 VULTURE_PAD=auto VULTURE_MUTANT=${MUTANT:-0} > /dev/null
L=$W/out.log
chk "auto: the pad is on at the start" $(grep -q "^pad: on (until a keyboard key is typed)" "$L" && echo ok)
chk "auto: the first A click answers the first question (cabinet-only start works)" $(grep -q "question answered: Shall I pick.* -> y" "$L" && echo ok)
chk "auto: an arrow moves the pointer" $(sed -n '/mark pad1/,/mark pad2/p' "$L" | grep -q "^TEST: used" && echo ok)
chk "auto: a typed keyboard key switches the pad off" $(grep -q "^pad: off, a keyboard key" "$L" && echo ok)
chk "auto: after that the arrows reach the game (the hero walks)" $(sed -n '/mark pad3/,/mark end/p' "$L" | grep -qE "^TEST: hero " && echo ok)
chk "auto: before that the arrow did not walk the hero" $(sed -n '/mark pad1/,/mark pad2/p' "$L" | grep -q "^TEST: hero " || echo ok)
[ "$FAILS" -eq 0 ] && echo "AUTO TEST OK" || echo "AUTO TEST FAILED ($FAILS)"
exit $((FAILS>0))
