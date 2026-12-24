#!/bin/sh
# The command buttons in the real game (host build with --test): D kick, E quaff, F zap, Start+A pick up, Start+B search, Start+C apply
# (player 2: N, O, P, Start+K, L, M).  Each must make the game do that command; with a dialog open they must do nothing.
# MUTANT=6 (ignores the dialog) and MUTANT=7 (E and F swapped) must FAIL.
HERE=$(cd "$(dirname "$0")" && pwd); W=${1:-${TMPDIR:-/tmp}/vulture-commands}; FAILS=0
for P in 1 2; do
  if [ "$P" = 1 ]; then A=a B=b C=c KICK=d QUAFF=e ZAP=f S=1 SEL=i; else A=k B=l C=m KICK=n QUAFF=o ZAP=p S=2 SEL=9; fi
  K="250:w:button_y;254:d:a;256:u:a;260:g:hero;10:w:button_c;14:d:a;16:u:a"
  chord() { echo "$1:m:$2;$(($1+2)):d:$S;$(($1+4)):d:$3;$(($1+6)):u:$3;$(($1+8)):u:$S"; }
  tap() { echo "$1:m:$2;$(($1+2)):d:$3;$(($1+4)):u:$3"; }
  esc() { echo "$1:d:$SEL;$(($1+2)):u:$SEL;$(($1+14)):d:$SEL;$(($1+16)):u:$SEL"; }   # cancels a question that may be open
  K="$K;$(chord 50 apply $C);$(esc 70);$(chord 90 pickup $A);$(esc 110);$(tap 130 quaff $QUAFF);$(esc 150);$(tap 170 zap $ZAP);$(esc 190);$(chord 210 search $B)"
  K="$K;250:m:dialog;252:d:$S;254:d:d;256:u:d;258:u:$S"                 # Start + D: the quit question opens
  K="$K;290:d:$QUAFF;292:u:$QUAFF;294:d:$ZAP;296:u:$ZAP;298:d:$KICK;300:u:$KICK;330:m:dialog_end;332:d:$SEL;334:u:$SEL"
  K="$K;$(tap 380 kick $KICK);$(esc 400);430:m:end;440:x:0"
  LOGD=$W/p$P; sh "$HERE/run_host.sh" "$LOGD" "$K" 200 VULTURE_PAD=on VULTURE_MUTANT=${MUTANT:-0} >/dev/null
  python3 - "$LOGD/out.log" "$P" > "$LOGD/result.txt" <<'PY'
import sys,re
P=sys.argv[2]; seg=None; segs={}; turns={}
for l in open(sys.argv[1],errors='replace'):
    if not l.startswith('TEST: '): continue
    l=l[6:].strip(); m=re.match(r'mark (\w+)',l)
    if m: seg=m.group(1); segs[seg]=[]; continue
    if seg: segs[seg].append(l)
def ok(c,n): print(('PASS: ' if c else 'FAIL: ')+'player %s: %s'%(P,n))
def has(seg,rx): return any(re.search(rx,l) for l in segs.get(seg,[]))
ok(has('apply',r'command 97') and (has('apply',r'anything to use or apply') or has('apply',r'use or apply')),'Start + C applies (asks / says there is nothing to apply)')
ok(has('pickup',r'command 44') and True,'Start + A picks up')
ok(has('quaff',r'command 113') and has('quaff',r'drink'),'E quaffs')
ok(has('zap',r'command 122') and has('zap',r'zap'),'F zaps')
ok(has('search',r'command 115') and not has('search',r'button down'),'Start + B searches (and is no right click)')
ok(not has('pickup',r'button down') and not has('apply',r'mode'),'Start + A is no left click, Start + C does not switch the mode')
ok(not has('dialog',r'command') and not has('dialog_end',r'command'),'with the quit question open E, F and D do nothing')
ok(has('kick',r'command 100') and (has('kick',r'In what direction') or has('kick',r'direction')),'D kicks (asks for a direction)')
PY
  cat "$LOGD/result.txt"; FAILS=$((FAILS+$(grep -c ^FAIL "$LOGD/result.txt")))
done
[ "$FAILS" -eq 0 ] && echo "COMMANDS TEST OK" || echo "COMMANDS TEST FAILED ($FAILS)"
exit $((FAILS>0))
