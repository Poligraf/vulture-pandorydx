#!/bin/sh
# Host-native button test (playbook 8.7): every cabinet button is pushed through the game's own input path (real SDL key events with the
# cabinet keys, the pad filter, the game's dispatcher) and the game's state is checked.  Usage: sh buttons_test.sh [workdir]
# Needs the host build:  sh build_host.sh --test      Prints PASS/FAIL per check; exit 0 only if all pass.  Mutants: MUTANT=1|2|3 sh buttons_test.sh
HERE=$(cd "$(dirname "$0")" && pwd)
W=${1:-${TMPDIR:-/tmp}/vulture-buttons}; FAILS=0
# player 1 keys; player 2's are the same script with these names swapped
script() { # $1 = 1 or 2
  if [ "$1" = 1 ]; then R=right L=left D=down U=up A=a B=b C=c E=e F=f S=1 Q=d SEL=i; else R=end L=home D=pgdn U=pgup A=k B=l C=m E=o F=p S=2 Q=n SEL=9; fi
  T=250
  echo "$T:p:x;$((T+1)):d:$R;$((T+11)):u:$R;$((T+14)):p:x"        # right: pointer x grows
  echo "$((T+20)):d:$L;$((T+50)):u:$L;$((T+54)):p:x"              # left (longer): x shrinks
  echo "$((T+60)):d:$D;$((T+70)):u:$D;$((T+74)):p:x"              # down: y grows
  echo "$((T+80)):d:$U;$((T+110)):u:$U;$((T+114)):p:x"            # up (longer): y shrinks
  echo "$((T+120)):d:$C;$((T+121)):u:$C;$((T+122)):d:$E;$((T+123)):u:$E;$((T+124)):d:$F;$((T+125)):u:$F;$((T+126)):d:$S;$((T+127)):u:$S"   # unused buttons
  echo "$((T+140)):w:button_y;$((T+142)):p:x;$((T+144)):d:$A;$((T+146)):u:$A"   # A clicks "yes" on the character question
  echo "$((T+150)):g:hero"
  echo "10:w:button_c;14:d:$A;16:u:$A"   # A on "Continue" closes the story text
  echo "60:w:hero_free;62:p:x;64:d:$A;66:u:$A"  # A on a free square next to the hero: the hero walks there
  echo "120:w:hero;122:d:$B;124:u:$B"                      # B right-clicks the hero
  echo "180:d:$S;182:d:$Q;184:u:$Q;186:u:$S"        # Start + D: "Save and quit?"
  echo "220:d:$SEL;222:u:$SEL"                                    # Select (Escape): the question is answered "no"
  echo "260:d:$S;262:d:$Q;264:u:$Q;266:u:$S"        # again
  echo "300:w:button_y;304:d:$A;306:u:$A"                  # A on "yes": saves and leaves with code 0
  echo "1500:x:9"                                                         # not reached when the game ended itself
}
check() { if [ "$2" = ok ]; then echo "PASS: $1"; else echo "FAIL: $1"; FAILS=$((FAILS+1)); fi; }
for P in 1 2; do
  KEYS=$(script $P | tr '\n' ';'); LOGD=$W/p$P
  RC=$(VULTURE_MUTANT=${MUTANT:-0} sh "$HERE/run_host.sh" "$LOGD" "$KEYS" 120 VULTURE_MUTANT=${MUTANT:-0} | sed 's/exit //')
  L=$LOGD/out.log
  python3 - "$L" "$RC" "$P" <<'PY' > "$LOGD/result.txt"
import sys,re
log=open(sys.argv[1],errors='replace').read().splitlines(); rc=sys.argv[2]; P=sys.argv[3]
t=[l[6:] for l in log if l.startswith('TEST: ')]
ptr=[tuple(map(int,m.groups())) for l in t for m in [re.match(r'pointer (\d+) (\d+)',l)] if m]
def ok(c,name): print(('PASS: ' if c else 'FAIL: ')+'player %s: %s'%(P,name))
ok(len(ptr)>=6,'pointer reports seen (%d)'%len(ptr))
if len(ptr)>=6:
    ok(ptr[1][0]>ptr[0][0],'right moves the pointer right %s -> %s'%(ptr[0],ptr[1]))
    ok(ptr[2][0]<ptr[1][0],'left moves it left %s -> %s'%(ptr[1],ptr[2]))
    ok(ptr[3][1]>ptr[2][1],'down moves it down %s -> %s'%(ptr[2],ptr[3]))
    ok(ptr[4][1]<ptr[3][1],'up moves it up %s -> %s'%(ptr[3],ptr[4]))
    ok(ptr[1][0]-ptr[0][0]<ptr[1][0]-ptr[2][0],'a longer hold goes further (right %d px, left %d px)'%(ptr[1][0]-ptr[0][0],ptr[1][0]-ptr[2][0]))
used=[l for l in t if l.startswith('used')]
ok(any(l.startswith('used') for l in t) and sum(1 for l in used)>=14,'the arrows, C, E, F and Start alone are all used up (%d key events swallowed)'%len(used))
ok(not any(l.startswith('button down') for l in t[:t.index([l for l in t if l.startswith('warp')][0])]) if any(l.startswith('warp') for l in t) else False,'no click before A was pressed')
ans=[l for l in t if l.startswith('question answered')]
ok(any('Shall I pick' in l and l.endswith('-> y') for l in ans),'A on "yes" answers the character question')
free=[tuple(map(int,m.groups())) for l in t for m in [re.match(r'free square (\d+) (\d+)',l)] if m]
heroes=[tuple(map(int,m.groups())) for l in t for m in [re.match(r'hero (\d+) (\d+)',l)] if m and m.group(1)!='0']
ok(bool(free) and bool(heroes) and free[0] in heroes,'A on a free square: the hero walked there (%s)'%(free[:1],))
ok(any(l.startswith('button down 3') for l in t),'B sends a right click')
ok(any(l.startswith('button down 1') for l in t),'A sends a left click')
ok(any(l.startswith('quit') for l in t),'Start + D asks to leave')
ok(any('question open: Save and quit' in l for l in t),'the "Save and quit?" question opened')
ok(any('Save and quit' in l and l.endswith('-> n') for l in ans),'Select answers it "no" (Escape)')
ok(any('Save and quit' in l and l.endswith('-> y') for l in ans),'A on "yes" answers it "yes"')
ok(rc=='0','the game left with exit code 0 (got %s)'%rc)
PY
  cat "$LOGD/result.txt"; grep -q FAIL "$LOGD/result.txt" && FAILS=$((FAILS+$(grep -c FAIL "$LOGD/result.txt")))
done
[ "$FAILS" -eq 0 ] && echo "BUTTON TEST OK" || echo "BUTTON TEST FAILED ($FAILS)"
exit $((FAILS>0))
