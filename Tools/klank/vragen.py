# What the fireworks (knal) and the railway (spoor) asked for, delivered in notes/klank/ at 24 kHz and in my own Art/Sounds
import sys; sys.path.insert(0, __file__.rsplit("/", 1)[0])
from klei import *
GIVE = WS.parent / "notes/klank"; ALL = {}
def make(f): ALL[f.__name__] = f; return f
def out(key, x, lufs=None, top=-1.5, circle=False):
    save(key, x, lufs, top, circle=circle); return save(key, x, lufs, top, sr=24000, where=GIVE, circle=circle)
def boom(hz=62, to=34, s=1.2, q=.28): t = T(s); f = to + (hz - to) * np.exp(-t / .09); return np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t / q) * np.minimum(1, t / .006)

@make
def knallen():
    r = []
    for key, a, d, rate, echo in (("vuur_knal_1", "knal_dicht", "vuur_knal_2", 1.06, (.46, .93, 1.37)), ("vuur_knal_2", "knal_doffe", "knal_groot", .97, (.38, .81, 1.5))):
        crack = part(old("firework_burst_1" if key[-1] == "1" else "firework_burst_2"), 0, .5, .001, .4); crack = low(crack, 2200, 1)
        body = trim(low(pitch(raw(a), rate), 2600, 1), -30); body = tidy(body[:int(2.4 * SR)], .004, 1.6); extra = low(trim(raw(d), -30)[:int(1.6 * SR)], 900, 1)
        first = mix((peak(boom(74 if key[-1] == "1" else 60)), 0, -3), (peak(body), 0, -3), (peak(tidy(extra, .003, 1.2)), .01, -9), (peak(crack), 0, -6))
        roll = low(raw("vuur_knal_ver"), 380, 1); roll = tidy(roll[:int(2.2 * SR)], .25, 1.5)
        y = mix((first, 0, 0), (peak(roll), .25, -13), *[(low(first[:int(1.1 * SR)] * env(1.1, (0, 0), (1.1, -40))[:int(1.1 * SR)], 900 / (k + 1), 1), t, -13 - 5 * k) for k, t in enumerate(echo)])[:int(2.5 * SR)]
        r.append(out(key, tidy(y, .001, .7), -12.5))
    return r
@make
def knal_klein():
    x = raw("vuur_knal_klein"); e = level(x, .01); at = .01 * int(e.argmax()); p = part(x, max(0, at - .03), at + .6, .002, .3); t = trim(p, -18)
    return [out("vuur_knal_klein", tidy(mix((peak(low(t, 2400, 1)), 0, -5), (peak(boom(190, 95, .3, .05)), .002, -3))[:int(.8 * SR)], .001, .25), -15)]
@make
def knal_ver(): return [out("vuur_knal_ver", tidy(low(raw("vuur_knal_ver"), 260, 2)[:int(3.5 * SR)], .02, 1.2), -20)]
@make
def fluit():
    x = raw("vuur_fluit"); t = T(1.6); g = rng("fluit"); f = 1150 * (1 + 1.1 * (t / 1.6) ** .8) * (1 + .012 * np.sin(2 * np.pi * 13 * t)); w = np.sin(2 * np.pi * np.cumsum(f) / SR) * env(1.6, (0, -60), (.12, -14), (.9, -3), (1.6, -46))
    rush = band(noise(1.6, 3), 300, 5200, 1) * env(1.6, (0, -30), (.07, 0), (.5, -5), (1.6, -42))
    return [out("vuur_fluit", mix((peak(low(part(x, 0, 1.6, .02, .7), 6000, 1)), 0, -9), (peak(rush), 0, -5), (w, 0, -15)), -20)]
def crackles():
    r = []
    for x in (raw("vuur_knetter"), old("firework_crackle"), old("fire_crackle")):
        y = high(x, 900, 2)
        r += [tidy(even(cut(y, t, .035, .002, .02), None, -1.5), .0004, .015) for t in onsets(y, .03, 9, (1500, 14000))[:40]]
    return r
@make
def knetter():
    y = sprinkle(crackles(), 2.5, 520, lambda u: min(.97, -np.log(1 - u * .985) * .19), "knetter", (.6, 1.35), 7); y = low(y, 7500, 1)
    return [out("vuur_knetter", mix((peak(hall(y, .7, -13)), 0, 0))[:int(2.5 * SR)] * env(2.5, (0, 0), (1.6, 0), (2.5, -30)), -19)]
@make
def ritsel():
    x = raw("vuur_ritsel"); y = texture(part(x, .3, 2.4), 4, .3, 5, "ritsel", loop=False)[:4 * SR]; dull = low(y, 2600, 1); k = np.linspace(0, 1, len(y))
    y = (low(y, 9000, 1) * (1 - k) + dull * k) * env(4, (0, -16), (.35, 0), (1.5, -4), (4, -34)); tiny = sprinkle(crackles(), 4, 260, None, "r", (.9, 1.8), 6) * env(4, (0, -20), (.5, 0), (4, -30))
    return [out("vuur_ritsel", mix((peak(y), 0, -2), (peak(low(tiny, 8000, 1)), 0, -12)), -22)]
@make
def fontein():
    y = texture(low(raw("vuur_fontein"), 7000, 1), 5, .25, 5, "fontein"); c = sprinkle(crackles(), 5, 230, None, "fc", (.7, 1.5), 7, loop=True)
    return [out("vuur_fontein", peak(y) * lin(-4) + peak(low(c, 7500, 1)) * lin(-9), -21, circle=True)]
@make
def wiel():
    s = 2.; t = T(s); turn = 2 * np.pi * 6 * t / s; y = texture(low(raw("vuur_wiel"), 7000, 1), s, .12, 6, "wiel"); a = (.55 + .45 * np.cos(turn)) ** 1.4
    f = np.round(1320 * s) / s; w = sum(lin(d) * np.sin(2 * np.pi * f * k * t + k * .055 * f / 1320 * 60 * np.sin(turn) / 6) for k, d in ((1, 0), (2, -13), (3, -22)))
    return [out("vuur_wiel", peak(y * (.35 + .65 * a)) * lin(-3) + w * (.3 + .7 * a) * lin(-21), -21, circle=True)]
@make
def lont(): return [out("vuur_lont", low(part(raw("vuur_lont"), .1, 1.6, .03, .09), 7500, 1), -20)]
@make
def oooh(): return [out("publiek_oooh", low(high(raw("publiek_oooh"), 90), 8000, 1)[:int(3.2 * SR)], -17)]

# ---- the railway
@make
def stoomfluit():
    x = raw("spoor_stoomfluit"); a = part(x, .05, .5, .05, .12); b = part(x, .1, 2.48, .06, .25); y = hall(mix((a, 0, -1), (b, .56, 0)), 1.3, -15)
    return [out("spoor_stoomfluit", low(tidy(y[:int(2.9 * SR)], .01, .4), 6000, 1), -17)]
@make
def puf():
    x = raw("spoor_puf_reeks"); o = onsets(x, .22, 6, (60, 3000)); r = []; h = band(noise(.5, 9), 250, 3200, 1) * env(.5, (0, -40), (.03, 0), (.12, -9), (.42, -48))
    p = [part(x, max(0, t - .02), t + .42, .01, .2) for t in o if t < 3.3]; p.sort(key=lambda s: -loud(s, .2)[0])
    for k, s in enumerate(p[:4]): r.append(out("spoor_puf" + (f"_{k + 1}" if k else ""), tidy(mix((peak(low(s, 3500, 1)), 0, -2), (peak(h), .085, -13 - k)), .01, .15)[:int(.45 * SR)], -20))
    return r
@make
def sis(): return [out("spoor_stoom_sis", low(part(raw("spoor_stoom_sis"), 0, 2.0, .15, .8), 6500, 1) * env(2., (0, -8), (.25, 0), (2, -30))[:2 * SR], -23)]
@make
def bel():
    s = modes(1.6, 1046, BELL, .001, 5); k = modes(.05, 3100, IRON, .0004, 6); one = mix((s, 0, 0), (k, 0, -16)); return [out("spoor_bel", low(tidy(hall(mix((one, 0, 0), (one[:int(1.1 * SR)], .5, -2)), .9, -18)[:int(1.7 * SR)], .001, .5), 7500, 1), -20)]
@make
def kolen():
    x = raw("spoor_kolen"); f = part(old("fire_burn"), 0, 1., .12, .7); return [out("spoor_kolen", mix((peak(low(x, 6000, 1)), 0, -2), (peak(low(f, 900, 1)), .55, -7))[:int(1.6 * SR)], -19)]
@make
def haard():
    b = texture(low(old("fire_burn"), 480, 1), 4, .5, 4, "haard"); c = sprinkle(crackles(), 4, 26, None, "hc", (.35, .7), 7, loop=True); return [out("spoor_vuur", peak(b) * lin(-3) + peak(low(c, 2000, 1)) * lin(-10), -24, circle=True)]
@make
def rijden():
    x = raw("spoor_rijden"); b = texture(low(x, 260, 1), 6, .6, 4, "rijden"); creaks = [t for t in onsets(x, .35, 7, (400, 5000))]; k = [part(band(x, 280, 3800, 1), max(0, t - .03), t + .5, .03, .3) for t in creaks[:10]]
    y = sprinkle(k, 6, 9, None, "kraak", (.75, 1.05), 5, loop=True) if k else np.zeros(6 * SR); air = texture(band(x, 200, 2500, 1), 6, .5, 4, "lucht")
    return [out("spoor_rijden", peak(b) * lin(-3) + peak(air) * lin(-13) + peak(y) * lin(-12), -23, circle=True)]
@make
def dadum():
    def hit(seed, d): return mix((modes(.3, 96, IRON, .002, seed, .3), 0, -1), (peak(band(noise(.09, seed), 180, 1500, 1) * np.exp(-T(.09) / .018)), 0, -10), (peak(boom(80, 46, .3, .06)), 0, -1))
    r = []
    for k, (gap, d) in enumerate(((.115, -2.5), (.112, -1.5), (.118, -3.5))): r.append(out("spoor_dadum" + (f"_{k + 1}" if k else ""), low(tidy(mix((hit(20 + k, 0), 0, 0), (hit(30 + k, 0), gap, d)), .002, .12), 1900, 1)[:int(.42 * SR)], -23))
    return r
@make
def zoef(): return [out("spoor_zoef", loop(shape(raw("spoor_zoef"), lambda f: lin(-5 / (1 + (90 / np.maximum(f, 1)) ** 4))), 4.6, 1.), -24, circle=True)]
@make
def optrek():
    # The converter of an electric locomotive, that climbs like a little tune: three notes, then away.
    s = 3.; t = T(s); steps = ((0, 174.6), (.75, 220.), (1.45, 261.6), (2.1, 349.2)); f = np.full(len(t), steps[0][1])
    for a, h in steps[1:]: f = np.where(t > a, h - (h - f) * np.exp(-np.maximum(0, t - a) / .035), f)
    f = f * (1 + .10 * np.clip((t - 2.35) / .65, 0, 1) ** 2); ph = 2 * np.pi * np.cumsum(f) / SR
    y = sum(lin(d) * np.sin(k * ph + k * .7) for k, d in ((1, 0), (2, -7), (3, -9), (4, -17), (5, -15), (6, -22), (7, -21))); y += .25 * np.sin(2 * ph * 1.002)
    hum = sum(lin(-6 * k) * np.sin(2 * np.pi * 50 * k * t) for k in (1, 2, 3, 4)); y = y * env(s, (0, -40), (.12, -2), (2.3, 0), (3, -36)) * (1 - .12 * np.sin(2 * np.pi * 8 * t)) + .35 * hum * env(s, (0, -30), (.2, 0), (2, -4), (3, -30))
    return [out("spoor_optrek", low(hall(y, .8, -17, tail=False), 3200, 1), -22)]
@make
def diesel(): return [out("spoor_diesel", loop(shape(raw("spoor_diesel"), lambda f: lin(-7 / (1 + (np.maximum(f, 1) / 55) ** 4))), 3.8, .8), -22, circle=True)]
@make
def hoorn():
    a = reed(.62, 370, 12, -7, 1200, 1) + .7 * reed(.62, 371.3, 12, -8, 1100, 2); b = reed(.72, 311.1, 12, -7, 1200, 3) + .7 * reed(.72, 312, 12, -8, 1100, 4); return [out("spoor_hoorn", low(tidy(hall(mix((a, 0, 0), (b, .56, 0)), 1.1, -13)[:int(1.75 * SR)], .004, .4), 4200, 1), -18)]
@make
def deur():
    p = modes(.7, 1318.5, BAR, .003, 1); q = modes(.8, 1046.5, BAR, .003, 2); x = old("door_slide"); return [out("spoor_deur", mix((p, 0, -6), (q, .2, -6), (peak(low(part(x, 0, 1.1, .12, .35), 4200, 1)), .5, -9))[:int(1.7 * SR)], -23)]
@make
def conducteur():
    def blow(s, seed):
        t = T(s); g = rng(seed); trill = .5 + .5 * np.sin(2 * np.pi * np.cumsum(43 + 4 * np.sin(2 * np.pi * 3 * t)) / SR); f = 2350 * (1 + .012 * trill); ph = 2 * np.pi * np.cumsum(f) / SR
        y = (np.sin(ph) + .5 * np.sin(ph * 1.176 + 1) + .15 * np.sin(2 * ph)) * (.55 + .45 * trill); return y * env(s, (0, -40), (.02, 0), (s - .04, -1), (s, -45)) + band(noise(s, seed), 1800, 5000, 1) * .22 * env(s, (0, -40), (.02, 0), (s - .04, -2), (s, -45))
    return [out("spoor_conducteur", low(tidy(hall(mix((blow(.2, 1), 0, 0), (blow(.42, 2), .32, 0)), .9, -15)[:int(1.2 * SR)], .002, .35), 5000, 1), -22)]
@make
def gong(): return [out("spoor_gong", low(tidy(hall(mix(*[(modes(1.5, h, BAR, .006, k), .42 * k, -.8 * k) for k, h in enumerate((659.3, 523.3, 659.3))]), 1.6, -12)[:int(2.3 * SR)], .003, .7), 5000, 1), -21)]
@make
def wissel():
    c = mix((modes(.3, 240, IRON, .0008, 41, .1), 0, 0), (modes(.25, 330, IRON, .0008, 42), .07, -5), (peak(boom(110, 60, .25, .05)), 0, -2)); t = T(.6); h = sum(lin(-5 * k) * np.sin(2 * np.pi * 98 * k * t) for k in range(1, 7)) * env(.6, (0, -30), (.06, 0), (.5, -2), (.6, -40))
    return [out("spoor_wissel", low(mix((h, 0, -13), (c, .42, 0)), 3500, 1), -22)]
@make
def slagboom():
    s = 2.3; t = T(s); f = 118 * (1 - .35 * np.exp(-t / .12)) * (1 - .3 * np.clip((t - 2.) / .3, 0, 1)); ph = 2 * np.pi * np.cumsum(f) / SR; y = sum(lin(d) * np.sin(k * ph) for k, d in ((1, 0), (2, -4), (3, -12), (4, -10), (6, -17), (9, -24))) + .5 * band(noise(s, 8), 300, 2500, 1)
    return [out("spoor_slagboom", low(mix((y * env(s, (0, -40), (.12, 0), (2., -1), (s, -40)), 0, -8), (modes(.2, 420, WOOD, .001, 9), 2.26, -2)), 3000, 1), -25)]
@make
def koe():
    x = trim(old("cow_moo"), -30); return [out("spoor_koe", low(hall(mix((peak(x[:int(1.8 * SR)]), 0, 0), (low(peak(pitch(x[:int(1.8 * SR)], .86)), 1500, 1), 1.25, -7)), .4, -16)[:int(3. * SR)], 4500, 1), -21)]
if __name__ == "__main__":
    from concurrent.futures import ProcessPoolExecutor
    want = sys.argv[2:] or list(ALL)
    with ProcessPoolExecutor(3) as pool: jobs = [(n, pool.submit(ALL[n])) for n in want]
    done = []
    for n, j in jobs:
        try: done += j.result()
        except Exception as e: print(n, "FAILED", repr(e))
    for k, y in done:
        l, a = loud(y); circle = any(k == c for c in ("vuur_fontein", "vuur_wiel", "spoor_vuur", "spoor_rijden", "spoor_zoef", "spoor_diesel"))
        print(f"{k:20s} {len(y) / SR:5.2f}s  loudest {l:6.1f}  peak {db(np.abs(y).max()):5.1f}  centre {centre(y):5.0f}" + (f"  seam {seam(y):5.1f} dB" if circle else f"  ends {db(abs(y[0])):.0f} {db(abs(y[-1])):.0f}"))
    picture(done, sys.argv[1], cols=6, w=310, h=150)
