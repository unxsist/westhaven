#!/usr/bin/env python3
"""Art/Cabin/<Id>/cabin.json (Tools/Mods/cabin.py) and Tools/Seats*.json (by hand) -> Source/Eiland/IslandCabins.inl.
The builder has +Y to the left and true size; the game has +Y to the right, and some models are scaled (Tools/ModScales.json)."""
import json, math
from pathlib import Path
R = Path(__file__).resolve().parents[1]
scales = json.loads((R / 'Tools/ModScales.json').read_text())
hand = {}                                    # Seats.json is mine; whoever adds rides brings a file of his own (SeatsWagens.json)
for f in sorted((R / 'Tools').glob('Seats*.json')): hand.update(json.loads(f.read_text()))
ROOM = {'car': 'Car', 'truck': 'Truck', 'heli': 'Heli', 'plane': 'Plane', 'boat': 'Boat', 'bike': 'Bars'}
num = lambda v: ('%.4f' % v).rstrip('0').rstrip('.').replace('-0.', '-.') if abs(v) >= 5e-5 else '0.'
def real(v):
    t = num(v)
    return t if '.' in t else t + '.'
def three(p): return '{' + ','.join(real(x) for x in p) + '}'
def flip(p, k=1.): return [p[0] * k, -p[1] * k, p[2] * k]
def grips(helm, h, room, k):
    g = h.get('grips')
    if g is None: g = [flip(p, k) for p in helm['grips']] if helm and helm.get('grips') and (room in ('Bars', 'Plane', 'Heli') or helm.get('rim', 0) > .33 / k) else []
    return '%d,{%s,%s},%d},' % (len(g), three(g[0] if g else [0, 0, 0]), three(g[1] if len(g) > 1 else [0, 0, 0]), h.get('pod', 0))
fits = json.loads((R / 'Tools/Dials.json').read_text()) if (R / 'Tools/Dials.json').exists() else {}
found = json.loads((R / 'Tools/Mirrors.json').read_text()) if (R / 'Tools/Mirrors.json').exists() else {}      # Tools/Mods/spiegels.py
def mirrors(i, h, j, eye, hang, room, k):
    """The glass in the middle, on the left door and on the right one: what the model has, what was written by hand (mirrors: [[x, y, z, nx, ny, nz, wide, tall, side], ...]), or our own in the middle."""
    row = lambda p, n, w, t, side, own: '{%s,%s,%s,%s,%d,%s}' % (three(p), three(n), real(w), real(t), side, 'true' if own else 'false')
    if h.get('mirrors') is False: return '{}'
    if 'mirrors' in h: return '{' + ','.join(row(m[:3], m[3:6], m[6], m[7], int(m[8]), False) for m in h['mirrors']) + '}'
    out = []
    for kind, side in (('in', 0), ('left', -1), ('right', 1)):
        good = [g for g in found.get(i, []) if g['kind'] == kind and (kind == 'in' or (g['normal'][0] < -.8 and abs(g['normal'][2]) < .3 and abs(g['yaw']) > (24 if kind == 'left' else 40)))]
        if good: g = max(good, key=lambda g: g['wide'] * g['tall'] * g['fill'] ** 2); out.append(row(flip(g['mid'], k), flip(g['normal']), g['wide'] * k, g['tall'] * k, side, False))
        elif kind == 'in' and room in ('Car', 'Truck') and j.get('screen'):
            # 26 degrees to the right of straight ahead and 13 up, a hand before the windscreen.
            g = j['screen']; mid, n = flip(g['mid'], k), flip(g['normal']); unit = lambda v: [x / math.sqrt(sum(y * y for y in v)) for x in v]; dot = lambda a, b: sum(x * y for x, y in zip(a, b))
            d = unit([1., math.tan(math.radians(26)), math.tan(math.radians(13)) / math.cos(math.radians(26))]); far = dot([a - b for a, b in zip(mid, eye)], n) / dot(d, n) if abs(dot(d, n)) > .05 else .7
            far = min(.78, max(.42, far - .14)); p = [a + b * far for a, b in zip(eye, d)]; back = unit([eye[0] - .4 - p[0], eye[1] - p[1], eye[2] - p[2]])
            out.append(row(p, back, .22, .066, 0, True))
    return '{' + ','.join(out) + '}'
holds = json.loads((R / 'Tools/Grips.json').read_text())      # the middle of the rim where his hands are (Tools/Mods/greep.py)
lines = []
for f in sorted((R / 'Art/Cabin').glob('*/cabin.json')):
    j = json.loads(f.read_text()); i = j['id']; k = float(scales.get(i, 1.)); h = hand.get(i, {})
    if h.get('skip'): continue
    eye = [a + b for a, b in zip(flip(h.get('eye') or j['eye'], k), h.get('move', [0, 0, 0]))]
    helm = j.get('helm'); rim = 0.; hub = axis = [0, 0, 0]; plane = 0.
    if helm:
        hub = flip(helm['hub'], k); axis = flip(helm['axis']); rim = helm.get('rim', helm['radius']) * k; plane = helm.get('plane', 0.) * k
    if 'hub' in h: hub, axis, rim = h['hub'], h['axis'], h['rim']
    # At arm's length from his wheel, as a grown-up sits: on top of it he saw neither his mirrors nor his dials.
    if h.get('room', ROOM.get(j['class'], 'Car')) in ('Car', 'Truck') and rim > .1 and 'move' not in h: eye = [eye[0] - min(.16, max(0., .36 - (hub[0] + axis[0] * plane - eye[0]))), *eye[1:]]
    # A boat and a big plane: his hands lie low there. Further back, and his look a little further down, so that he sees what he holds.
    low = lambda lens: math.degrees(math.atan(math.tan(math.radians(lens / 2)) * 9 / 16)); held = None
    if ROOM.get(j['class']) in ('Boat', 'Plane') and 'move' not in h and 'hub' not in h and helm:
        g = helm.get('grips') if len(helm.get('grips') or []) == 2 else None; ax = math.hypot(axis[0], axis[2]) or 1.; up = .54 * rim
        held = flip(g[0], k) if g else [hub[0] + axis[0] * plane + up * axis[2] / ax * (1 if axis[0] < 0 else -1), 0, hub[2] + axis[2] * plane + up * abs(axis[0]) / ax] if (.06 if ROOM[j['class']] == 'Boat' else .1) < rim < .33 else None
        if held and held[0] > eye[0]:
            eye = [eye[0] - min(.2, max(0., .42 - (held[0] - eye[0]))), *eye[1:]]; held = math.degrees(math.atan2(eye[2] - held[2], held[0] - eye[0]))
        else: held = None
    # The dials: where the model draws its own, or else what he looks at through his wheel.
    best = None
    for d in j.get('dials', []):
        w, t = d['u'][1] - d['u'][0], d['v'][1] - d['v'][0]
        if abs(d['mid'][1] - (h.get('eye') or j['eye'])[1]) < .13 and .085 < w < .45 and .05 < t < .2 and d['mid'][2] < j['eye'][2]:
            if best is None or w > best[0]: best = (w, t, d['mid'], d['normal'])
    if best: dials = (flip(best[2], k), flip(best[3]), min(best[0], .3) * k, min(best[1], .14) * k)
    elif j.get('cluster'): c = j['cluster']; far = c['far']; dials = (flip(c['mid'], k), flip(c['normal']), min(.26, .44 * far) * k, min(.10, .17 * far) * k)
    else: dials = ([0, 0, 0], [0, 0, 0], 0., 0.)
    if 'dials' in h: d = h['dials']; dials = (d[:3], d[3:6], d[6], d[7])
    # In the dashboard, not over it and not under its hood (measured from his eye by Tools/Mods/klokken.py).
    elif i in fits and dials[2] > .02:
        n = dials[1]; q = fits[i]; side = [-n[1] * n[0], 1 - n[1] * n[1], -n[1] * n[2]]; up = [side[1] * n[2] - side[2] * n[1], side[2] * n[0] - side[0] * n[2], side[0] * n[1] - side[1] * n[0]]; size = math.sqrt(sum(x * x for x in up)) or 1.; sign = 1 if up[2] > 0 else -1
        dials = ([p - sign * u / size * q['drop'] for p, u in zip(dials[0], up)], n, dials[2] * q['size'], dials[3] * q['size'])
        if q.get('pod'): h = {**h, 'pod': q['pod']}; dials[0][0] += q['near'][0]; dials[0][1] += q['near'][1]; to = [a - b for a, b in zip(eye, dials[0])]; far = math.sqrt(sum(x * x for x in to)); dials = (dials[0], [x / far for x in to], *dials[2:])      # it looks at him
    seat = j['bones'].get('seat_pside_f'); beside = flip(seat, k) if seat and i not in ('Kart', 'RedBullF1', 'Hornet') else [0, 0, 0]
    beside = h.get('beside', beside)
    hang = flip(j['hang'], k) if j.get('hang') and h.get('hang', True) is not False else [0, 0, 0]
    if isinstance(h.get('hang'), list): hang = h['hang']
    g = j.get('screen') if h.get('screen', True) else None
    pane = '{%s,%s,%s,%s,%s,%s,%s}' % (three(flip(g['mid'], k)), three(flip(g['normal'])), three(flip(g['up'])), *(real(g[n] * k) for n in ('low', 'high', 'left', 'right'))) if g else '{{0.,0.,0.},{0.,0.,0.},{0.,0.,0.},0.,0.,0.,0.}'
    room = h.get('room', ROOM.get(j['class'], 'Car'))
    # Behind a wheel: so far down that his hands on it and his dials are in the picture, and no further than the road can bear.
    look, lens = {'Bars': -15, 'Open': -9, 'Boat': -7}.get(room, -6), 76.
    if room in ('Car', 'Truck') and rim > .1:
        lens = 80.; up = .54 * rim; ax = math.hypot(axis[0], axis[2]) or 1.
        grip = [hub[0] + axis[0] * plane + up * axis[2] / ax * (1 if axis[0] < 0 else -1), hub[2] + axis[2] * plane + up * abs(axis[0]) / ax]      # height and depth of his hands on the rim
        down = math.degrees(math.atan2(eye[2] - grip[1], max(.12, grip[0] - eye[0]))); look = -max(6.5, min(10.5, down + 1. - low(lens)))
    if held is not None: look = -max(6., min(12., held + 2. - low(76.)))
    lines.append('        {"%s",Room::%s,%s,%s,%s,%s,%s,{%s,%s,%s,%s},%s,%s,%s,%s,%s,true,' % (i, room, three(eye), three(hub), three(axis), real(rim), real(plane), three(dials[0]), three(dials[1]), real(dials[2]), real(dials[3]),
        three(beside), three(hang), pane, real(math.radians(h.get('tilt', look))), real(h.get('fov', lens))) + grips(helm, h, room, k)[:-2] + ',%s,%s,%s},' % (mirrors(i, h, j, eye, hang, room, k), *((real(holds[i]['r'] * k), real(holds[i]['plane'] * k)) if i in holds and 'hub' not in h and holds[i]['r'] * k > .7 * rim and abs(holds[i]['plane'] * k - plane) < .05 else ('0.', '0.'))))
for i, h in hand.items():
    if h.get('own') is False:
        z = [0, 0, 0]; d = h.get('dials')
        lines.append('        {"%s",Room::%s,%s,%s,%s,%s,0.,{%s,%s,%s,%s},%s,%s,{{0.,0.,0.},{0.,0.,0.},{0.,0.,0.},0.,0.,0.,0.},%s,%s,false,' % (i, h['room'], three(h['eye']), three(h.get('hub', z)), three(h.get('axis', z)), real(h.get('rim', 0.)),
            three(d[:3] if d else z), three(d[3:6] if d else z), real(d[6] if d else 0.), real(d[7] if d else 0.), three(h.get('beside', z)), three(h.get('hang') or z), real(math.radians(h.get('tilt', -6))), real(h.get('fov', 76.))) + grips(None, h, h['room'], 1.))
(R / 'Source/Eiland/IslandCabins.inl').write_text('// Generated by Tools/GenerateSeats.py out of Art/Cabin/*/cabin.json and Tools/Seats.json. Do not edit.\n' + '\n'.join(lines) + '\n')
print(len(lines), 'seats')
