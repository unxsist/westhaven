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
    f = [r for r in rows if re.search(r'Fatal|Assertion|Unhandled|WESTHAVEN_TAAL_MIST|it does not start again', r[1])]
    check(not f, f'{name}: no fault in the logs' if not f else f'{name}: {len(f)} faults in the logs'); [out.append('  - ' + r[1][:200]) for r in f[:4]]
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
    rows = read('PakWie*.log'); robot(rows, 'Wie/WieProef.txt', 'The robot', True); faults(rows, 'One game'); c = changes(rows)
    check(len(c) == 2 and all(x[2] for x in c), f'the game changed player {len(c)} times and came back each time (2 expected)')
    for who, first, end in c: out.append(f'  - to player {who}: first picture after {first:.1f} s, playing after **{end:.1f} s**' if first is not None and end is not None else f'  - to player {who}: it did not come back')
    out += ['- ' + r[7:] for r in say('ALLEEN ') if 'over after' in r]; boxes = glob.glob(os.path.join(L, 'Wie/Doos/*.txt')); out.append(f'- the black box wrote {len(boxes)} files in real games: ' + ', '.join(f'{os.path.getsize(b) / 1024:.0f} KB' for b in boxes))
if part != 'alleen':
    out.append('\n## Two halves with the real "Samen spelen.exe"'); rows0, rows1 = read('PakHelft0*.log'), read('PakHelft1*.log')
    check(bool(say('SAMEN both play')), (say('SAMEN both play') or ['SAMEN the two halves never both played'])[0][6:]); robot(rows0, 'Helft/WieProef-links.txt', 'Left', True); robot(rows1, 'Helft/WieProef-rechts.txt', 'Right', False)
    check(any(x[1].startswith('WIE_GOOD') and 'terug als papa' in x[1] for x in rows1), 'right: from a new player to his father, and back in the game by itself')
    check(bool(say('SAMEN change:')), (say('SAMEN change:') or ['SAMEN change: the change of the right half was not seen'])[0][14:]); faults(rows0 + rows1, 'Two halves')
    try: book = open(os.path.join(L, 'Samen.log'), encoding='utf-8', errors='replace').read()
    except OSError: book = ''
    check('0000004d' in book.lower(), 'the button saw number 77 and started that half again'); check('SAMEN over after' in '\n'.join(beast) and any(r.endswith('says 0') for r in say('SAMEN over after')), 'the button closed both by itself with 0'); out += ['- ' + r[6:] for r in say('SAMEN server')]
out.append('\n## The PC'); check(bool(say('CLEAN True')), 'nothing of ours stays in the package, and the copy of the save is gone'); out += ['- ' + r for r in beast if r.startswith('memory:') or 'NOT ENOUGH MEMORY' in r or 'REFUSED' in r or 'NO ROOM' in r or 'took too long' in r]
if code: bad.append(f'code {code}'); out.append(f'- the runner ended with code {code}')
shots = sorted(glob.glob(os.path.join(L, '*', 'wie-*.png'))); out.append(f'\nPictures ({len(shots)}): ' + (os.path.abspath(L) + '/Wie and /Helft; look at them, the robot does not.' if shots else '**none**'))
print(f'# Players in the package: {"NOT GOOD (" + str(len(bad)) + ")" if bad else "ALL GOOD"}\n'); print('\n'.join(out)); sys.exit(1 if bad else 0)
