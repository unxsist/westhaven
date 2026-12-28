#!/usr/bin/env python3
# One page about the players in the package, out of what pakspelers.sh brought back:   pakblad.py <folder> <part> <code>.   Ends with 0 only when everything is good.
import glob, os, re, sys
from datetime import datetime
L, part, code = sys.argv[1], sys.argv[2], int(sys.argv[3]); bad = []; out = []
line = re.compile(r'^\[(\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3})\]\[[^\]]*\](.*)')
def read(pattern):
    rows = []
    for f in sorted(glob.glob(os.path.join(L, pattern))):
        for r in open(f, encoding='utf-8', errors='replace'):
            m = line.match(r.rstrip('\r\n'))
            if m: rows.append((datetime.strptime(m[1] + '000', '%Y.%m.%d-%H.%M.%S:%f'), re.sub(r'^LogTemp: (Display|Error|Warning): ', '', m[2]), os.path.basename(f)))
    return sorted(set(rows), key=lambda r: r[0])                 # a log and its reserve copy say the same
def state(f):
    try: return dict(r.strip().split('=', 1) for r in open(os.path.join(L, f), encoding='utf-8', errors='replace') if '=' in r)
    except OSError: return {}
def check(ok, what):
    out.append(('- good: ' if ok else '- **WRONG**: ') + what); ok or bad.append(what); return ok
def robot(rows, page, name, whole):
    s = state(page); good, wrong = int(s.get('good', 0)), int(s.get('bad', 0)); ready = [r for r in rows if r[1].startswith('WIE_READY')]
    check(good > 0 and wrong == 0 and (ready or not whole), f'{name}: {good} steps good, {wrong} wrong' + ('' if ready else ', it did not reach its last step' if whole else ' (the button stopped it after its last step, as it should)'))
    for r in rows:
        if r[1].startswith('WIE_FAIL'): out.append('  - ' + r[1][:230])
def faults(rows, name):
    f = [r for r in rows if re.search(r'Fatal|Assertion|Unhandled|WESTHAVEN_TAAL_MIST|it does not start again|have a fallback mesh|Set new viewmode|WESTHAVEN_SPAAR.*NOT GOOD', r[1])]
    check(not f, f'{name}: no fault in the logs' if not f else f'{name}: {len(f)} faults in the logs'); [out.append('  - ' + r[1][:200]) for r in f[:4]]
def quiet(rows, name):
    s = [r[1] for r in rows if r[1].startswith('WESTHAVEN_STIL')]
    check(bool(s) and all(r.endswith(' off') for r in s), f'{name}: no line of the engine can come on his screen ({len(s)} times said)' if s else f'{name}: the log does not say whether the lines of the engine are off')
def changes(rows):
    k = []
    for i, r in enumerate(rows):
        m = re.search(r'the game starts again for player (\d+)', r[1])
        if not m: continue
        end = next((x for x in rows[i:] if x[1].startswith('WIE_GOOD') and re.search(r'speler \d speelt', x[1]) and 'even' not in x[1]), None); first = next((x for x in rows[i:] if 'WIE_BEGIN' in x[1]), None)
        k.append((m[1], (first[0] - r[0]).total_seconds() if first else None, (end[0] - r[0]).total_seconds() if end else None))
    return k
try: beast = [r.rstrip() for r in open(os.path.join(L, 'beast.txt'), encoding='utf-8', errors='replace')]
except OSError: beast = []
say = lambda w: [r for r in beast if w in r]
if say('HE IS PLAYING'): print('# Players in the package: NOT PROVEN\n\nHe was playing. Everything of ours stopped; run it once more later.\n\nCleaned up: ' + ('yes' if say('CLEAN True') else '**NO, look at `Candidate\\Windows\\Eiland\\Saved_*`**')); sys.exit(9)
out.append('## One game: the cards, a new player, change, back, his father\'s list') if part != 'samen' else None
if part != 'samen':
    rows = read('PakWie*.log'); robot(rows, 'Wie/WieProef.txt', 'The robot', True); faults(rows, 'One game'); quiet(rows, 'One game'); c = changes(rows)
    check(len(c) == 2 and all(x[2] for x in c), f'the game changed player {len(c)} times and came back each time (2 expected)')
    for who, first, end in c: out.append(f'  - to player {who}: first picture after {first:.1f} s, playing after **{end:.1f} s**' if first is not None and end is not None else f'  - to player {who}: it did not come back')
    codes = next((r.split(':', 1)[1].split() for r in say('ALLEEN codes:')), []); check(len(codes) > 0 and all(c == '0' for c in codes), 'every program of the one game ended with code 0' if codes and all(c == '0' for c in codes) else f'the programs of the one game ended with {" ".join(codes) or "?"} (0 expected; 777003 = something used after it was gone)')
    out += ['- ' + r[7:] for r in say('ALLEEN ') if 'over after' in r]; boxes = glob.glob(os.path.join(L, 'Wie/Doos/*.txt')); check(any('_speler1' in b for b in boxes), f'the black box wrote {len(boxes)} files (a game with less than twenty seconds of play gets none): ' + ', '.join(f'{os.path.basename(b)[20:]} {os.path.getsize(b) / 1024:.1f} KB' for b in boxes))
runs = sorted({m[1] for m in (re.match(r'SAMEN(\d\w*) ', r) for r in beast) if m}); table = []; WAY = {'0': 'as it is', '1': 'the card', '2': 'the priority', '3': 'both', '6': 'the priority, only while the other one needs it', '7': 'all of it'}
def numbers(words): return {k: float(v) for k, v in re.findall(r'(\w+)=(-?[\d.]+)', words)}
if part != 'alleen':
    if not runs: out.append('\n## Two halves with the real "Samen spelen.exe"'); check(False, 'they were not played: ' + ('; '.join(say('SAMEN') + say('REFUSED')) or 'the runner says nothing'))
    start = []
    for k in runs:
        way, _, turn = k.partition('b'); name = WAY.get(way, '?') + (f', the second waits until {int(turn) / 10:.0f} %' if turn and turn != '0' else '')
        mine = lambda w: next((r[7:] for r in beast if r.startswith(f'SAMEN{k} {w}')), None); H = f'Helft{k}'; rows0, rows1 = read(f'PakHelft{k}-0*.log'), read(f'PakHelft{k}-1*.log')
        out.append(f'\n## Two halves with the real "Samen spelen.exe", -IslandKalm={way} ({name})'); check(bool(mine('both play')), mine('both play') or 'the two halves never both played')
        robot(rows0, H + '/WieProef-links.txt', 'Left', True); robot(rows1, H + '/WieProef-rechts.txt', 'Right', False)
        check(any(x[1].startswith('WIE_GOOD') and 'terug als papa' in x[1] for x in rows1), 'right: from a new player to his father, with his father\'s own stars, and back in the game by itself')
        check(any(x[1].startswith('WIE_GOOD') and 'eigen save' in x[1] for x in rows1), 'nobody has the save of another one'); faults(rows0 + rows1, 'Two halves'); quiet(rows0 + rows1, 'Two halves')
        try: book = open(os.path.join(L, f'Samen{k}.log'), encoding='utf-8', errors='replace').read()
        except OSError: book = ''
        check('0000004d' in book.lower(), 'the button saw number 77 and started that half again'); over = mine('over after'); check(bool(over) and over.endswith('says 0'), 'the button closed both by itself with 0')
        boxes = [open(b, encoding='utf-8', errors='replace').read() for b in sorted(glob.glob(os.path.join(L, H, 'Doos/*links.txt')))]
        check(len(boxes) == 1 and all(w in boxes[0] for w in ('scherm wiel n=1 ', 'scherm voor-papa n=1 ')) and boxes[0].rstrip().endswith('einde'), f'the black box of the left half is written ({len(boxes)}), and knows the wheel and "Voor papa"')
        calm = [r[1] for r in rows1 if 'WESTHAVEN_KALM' in r[1]]; check((len(calm) > 0) == (way != '0') and (not int(way) & 2 or [r for r in calm if 'goes first' in r][-1:] != [] and 'goes first: no' in [r for r in calm if 'goes first' in r][-1]), f'-IslandKalm={way}: ' + ('off' if not calm else '; '.join(r[15:] for r in calm)))
        dials = [r[1] for r in rows0 + rows1 if 'SAMEN_DIALS NOT GOOD' in r[1]]; check(not dials, 'the pools stand as they were asked' if not dials else dials[0][:200])
        full = [float(m[1]) for m in (re.search(r'WESTHAVEN_CARD (\d+) MB', r[1]) for r in rows0 + rows1) if m]; a, c = numbers(mine('change:') or ''), numbers(mine('card:') or ''); check(bool(a), 'the change of the right half was measured')
        slow = [(int(m[1]), int(m[2])) for m in re.finditer(r'^beeld ms=(\d+) t=(\d+)', boxes[0], re.M)] if boxes else []; slow = [ms for ms, at in slow if at > 5]
        # Up to where the left robot is done: it closes the game, and those zeros are nobody's pictures.
        pace = [int(float(x)) for x in re.findall(r'[\d.]+', (mine('seconds:') or 'seconds: ')[9:])]; ended = bool(pace) and pace[-1] == 0
        while pace and pace[-1] == 0: pace.pop()
        if ended: pace = pace[:-1]
        if pace: a.update(worst=min(pace), under25=sum(x < 25 for x in pace), average=sum(pace) / len(pace))
        out.append('  - the left half, second by second until it closed: ' + (' '.join(map(str, pace)) or '?'))
        t0 = min(r[0] for r in rows0 + rows1) if rows0 and rows1 else None; at = lambda rows, w: next(((r[0] - t0).total_seconds() for r in rows if r[1].startswith('WIE_GOOD') and w in r[1]), None) if t0 else None
        l, r = at(rows0, 'in het spel als speler 1'), at(rows1, 'in het spel als speler 2'); ask = numbers(mine('asked:') or ''); held = [m[1] for m in (re.search(r'WESTHAVEN_BEURT waited ([\d.]+) s', x[1]) for x in rows0 + rows1) if m]
        start.append(f"| {k} {name} | {'?' if l is None else f'{l:.0f}'} s | {'?' if r is None else f'{r:.0f}'} s | {', '.join(held) or '0'} s | {ask.get('most', 0):.1f} GB |")
        g = lambda d, w, f='.1f': format(d[w], f) if w in d else '?'
        table.append(f"| {k} {name} | **{g(a, 'worst', '.0f')}** | **{g(a, 'under25', '.0f')} s** | {g(a, 'average', '.0f')} | {max(slow, default=0)} ms | {g(a, 'plays')} s | {g(c, 'start')} > {g(c, 'settled')} | {g(c, 'other')} > {g(c, 'otherleast')} | {g(c, 'before')} > {g(c, 'whole')} | {max(full, default=0):.0f} MB |")
    if start: out += ['\n## The start: both choose at the same moment', '', '| -IslandKalm b -IslandBeurt | left plays after | right plays after | one of them waited | the two games ask the PC for, at most |', '|' + '---|' * 5] + start
    if table: out += ['\n## What the half that plays on notices while the other one changes player', '', '| -IslandKalm | its worst second | under 25 pictures | average | its longest picture | the other one plays again after | GB on the card: the one that starts, most > at the end | GB: the one that plays on, before > least | GB: the whole card, before > most | too little |', '|' + '---|' * 10] + table
out.append('\n## The PC'); check(bool(say('CLEAN True')), 'nothing of ours stays in the package, and the copy of the save is gone'); out += ['- ' + r for r in beast if r.startswith('memory:') or 'NOT ENOUGH MEMORY' in r or 'REFUSED' in r or 'NO ROOM' in r or 'took too long' in r]
if code: bad.append(f'code {code}'); out.append(f'- the runner ended with code {code}')
shots = sorted(glob.glob(os.path.join(L, '*', 'wie-*.png'))); out.append(f'\nPictures ({len(shots)}): ' + (os.path.abspath(L) + '/Wie and /Helft; look at them, the robot does not.' if shots else '**none**'))
print(f'# Players in the package: {"NOT GOOD (" + str(len(bad)) + ")" if bad else "ALL GOOD"}\n'); print('\n'.join(out)); sys.exit(1 if bad else 0)
