#!/bin/sh
# Hero mode in the real game (host build with --test): C switches to hero mode, then every direction (single keys, a diagonal with the
# two keys a tick apart, and a long hold) must move the hero exactly that way; in pointer mode, and with a dialog open, the arrows move
# the pointer and never the hero.  Both players' keys.  MUTANT=4 (diagonal assist off) must make it FAIL.
HERE=$(cd "$(dirname "$0")" && pwd); W=${1:-${TMPDIR:-/tmp}/vulture-hero}; FAILS=0
for P in 1 2; do
  if [ "$P" = 1 ]; then R=right L=left D=down U=up A=a S=1 Q=d SEL=i C=c; else R=end L=home D=pgdn U=pgup A=k S=2 Q=n SEL=9 C=m; fi
  K="250:d:y;252:u:y;260:g:hero;10:w:button_c;14:d:a;16:u:a"        # answer the character question; close the story ... (clicks need pad on)
  K="250:w:button_y;254:d:$A;256:u:$A;260:g:hero;10:w:button_c;14:d:$A;16:u:$A"
  K="$K;40:m:pointer1;42:d:$R;52:u:$R;60:m:pointer2"                  # pointer mode: the arrow moves the pointer, not the hero
  K="$K;70:d:$C;72:u:$C;75:m:hero_mode"
  T=100
  # 8 directions, each pressed for 50 ticks (about 0.8 s), diagonals with the second key one tick late; 20 ticks between
  n=0
  for dir in "N:$U:" "NE:$U:$R" "E:$R:" "SE:$D:$R" "S:$D:" "SW:$D:$L" "W:$L:" "NW:$U:$L"; do
    name=${dir%%:*}; rest=${dir#*:}; k1=${rest%%:*}; k2=${rest#*:}
    K="$K;$T:m:$name;$((T+1)):d:$k1"
    [ -n "$k2" ] && K="$K;$((T+2)):d:$k2"
    K="$K;$((T+50)):u:$k1"; [ -n "$k2" ] && K="$K;$((T+51)):u:$k2"
    T=$((T+75))
  done
  K="$K;$T:m:dialog;$((T+2)):d:$S;$((T+4)):d:$Q;$((T+6)):u:$Q;$((T+8)):u:$S;$((T+40)):d:$R;$((T+60)):u:$R;$((T+80)):m:dialog_end;$((T+82)):d:$SEL;$((T+84)):u:$SEL"
  T=$((T+120)); K="$K;$T:d:$C;$((T+2)):u:$C;$((T+10)):m:back;$((T+12)):d:$R;$((T+22)):u:$R;$((T+40)):m:end;$((T+50)):x:0"
  LOGD=$W/p$P; sh "$HERE/run_host.sh" "$LOGD" "$K" 200 VULTURE_MUTANT=${MUTANT:-0} >/dev/null
  python3 - "$LOGD/out.log" "$P" > "$LOGD/result.txt" <<'PY'
import sys,re
P=sys.argv[2]; seg=None; segs={}; hero=None; order=[]
ptr={}
for l in open(sys.argv[1],errors='replace'):
    if not l.startswith('TEST: '): continue
    l=l[6:].strip()
    m=re.match(r'mark (\w+)',l)
    if m: seg=m.group(1); segs[seg]=[]; order.append(seg); continue
    m=re.match(r'hero (\d+) (\d+)',l)
    if m:
        hero=(int(m.group(1)),int(m.group(2)))
        if seg: segs[seg].append(hero)
        continue
    m=re.match(r'pointer (\d+) (\d+)',l)
    if m and seg: ptr.setdefault(seg,[]).append((int(m.group(1)),int(m.group(2))))
    if l.startswith('mode') and seg: segs.setdefault(seg+'_mode',[]).append(l)
def ok(c,n): print(('PASS: ' if c else 'FAIL: ')+'player %s: %s'%(P,n))
# Vulture's isometric view: a key moves the hero on the SCREEN, so up is map north-west, right is north-east, and so on
D={'N':(-1,-1),'NE':(0,-1),'E':(1,-1),'SE':(1,0),'S':(1,1),'SW':(0,1),'W':(-1,1),'NW':(-1,0)}
# the hero position when each segment starts = last position seen before its mark; rebuild from the full list
pos=[]; seg=None; start={}; last=None
for l in open(sys.argv[1],errors='replace'):
    if not l.startswith('TEST: '): continue
    l=l[6:].strip()
    m=re.match(r'mark (\w+)',l)
    if m: seg=m.group(1); start[seg]=last; segs[seg]=[]; continue
    m=re.match(r'hero (\d+) (\d+)',l)
    if m: last=(int(m.group(1)),int(m.group(2))); 
    if m and seg: segs[seg].append(last)
ok(len(segs.get('pointer1',[]))==0 and len(segs.get('pointer2',[]))==0,'pointer mode: an arrow does not move the hero')
moved=0; longest=0; wrong=[]
for name,(dx,dy) in D.items():
    s=segs.get(name,[]); p=start.get(name)
    cur=p; n=0
    for h in s:
        d=(h[0]-cur[0],h[1]-cur[1]); cur=h
        if d==(0,0): continue            # only the turn counter changed: the hero did not move
        n+=1
        if d!=(dx,dy): wrong.append((name,d))
    moved+= n>0; longest=max(longest,n)
ok(not wrong,'every hero step goes exactly the way pressed, diagonals included %s'%(wrong[:3],))
ok(moved>=2,'the hero moved in at least 2 of the 8 directions, the rest being walls (%d)'%moved)
ok(longest>=2,'a held arrow repeats steps (longest run %d squares)'%longest)
ok(len(segs.get('dialog',[]))==0 and len(segs.get('dialog_end',[]))==0,'with a dialog open the arrows do not move the hero')
ok(len(segs.get('back',[]))==0,'after C again the arrows are the pointer\'s')
modes=[l for l in open(sys.argv[1],errors='replace') if 'pad: hero' in l or 'pad: pointer' in l]
ok(len(modes)==2 and 'hero' in modes[0] and 'pointer' in modes[1],'C switches to hero mode and back')
PY
  cat "$LOGD/result.txt"; FAILS=$((FAILS+$(grep -c ^FAIL "$LOGD/result.txt")))
done
[ "$FAILS" -eq 0 ] && echo "HERO TEST OK" || echo "HERO TEST FAILED ($FAILS)"
exit $((FAILS>0))
