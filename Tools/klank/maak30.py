# The wind tunnel and the little plane with another nose (werf, seventh list), 23 December. Calculated; nothing bought.
from maak28 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
@make
def wind():
    s = 6.; t = T(s); w = lambda a, b, sd, tilt: peak(steady(a, b, s, sd, tilt, 1)); hum_ = sum(np.sin(2 * np.pi * 66 * k * t + k) * k ** -1.3 for k in range(1, 8)) * (1 + .10 * np.sin(2 * np.pi * 5 * t))
    r = give("wind_tunnel", dull(w(90, 900, "wt1", -3) * np.clip(1 + .12 * slow(s, .7, "wt2"), .6, 1.5) + .22 * w(900, 2600, "wt3", -5) + .34 * peak(hum_), 1900, 1), -23, circle=True)
    L = []; a = 0.; gap = .045
    for i in range(15): L.append((peak(mix((modes(.09, 480 if i % 2 else 430, IRON, .0012, f"ww{i % 3}"), 0, -5), (knock(150 + 8 * (i % 3), .08, f"wx{i % 3}", 900), 0, 0))), a, -1.5 * abs(np.sin(i)))); a += gap; gap *= 1.045
    up = 1.2; fan = peak(band(noise(up, "wy"), 150, 1100, 1) * env(up, (0, -34), (.5, 0), (up, -40))); tone = whistle(((0, 70), (.7, 190), (up, 200)), up, "wz", .1) * env(up, (0, -40), (.6, 0), (up, -44))
    r += give("wind_wiel", near(low(mix(*L, (fan, .35, -4), (tone, .35, -5)), 1700, 1), .4, -18), -22)
    d = 1.5; oil = peak(band(noise(d, "wd1"), 160, 1100, 1) * np.clip(1 + .3 * slow(d, 11., "wd2")[:int(d * SR)], .3, 2) * env(d, (0, -30), (.1, 0), (d - .1, -3), (d, -34))); toot = lambda f, sd: whistle(((0, f * .8), (.12, f), (.3, f * 1.02), (.36, f * .9)), .36, sd, .05) * env(.36, (0, -28), (.05, 0), (.28, -2), (.36, -42))
    r += give("wind_dak", hall(low(mix((oil, 0, -4), (peak(creak(((0, 26), (.7, 40), (1.4, 22)), 1.4, "wd3", ((240, 5), (480, 4)), 1000)), .05, -10), *[(toot(f, f"wd{i}t"), .15 + .48 * i, -4) for i, f in enumerate((523.25, 659.26, 783.99))], (knock(80, .25, "wd4", 500), 1.55, 0), (knock(74, .28, "wd5", 450), 1.68, -2)), 1900, 1), 1., -15, 1100, .03)[:int(2.7 * SR)], -21)
    r += give("wind_knal", hall(low(mix((boom(135, 55, .5, .11), 0, 0), (peak(drop(165, .07, 1.9)), 0, -4), (peak(tooth(.5, 150, 1300, "wk1", (0, -12), (.02, 0), (.5, -42))), 0, -3), (whistle(((0, 380), (.25, 900), (1.6, 2050)), 1.6, "wk2", .12) * env(1.6, (0, -34), (.15, 0), (.7, -7), (1.6, -46)), .06, -7), (peak(tooth(1.4, 500, 1900, "wk3", (0, -34), (.2, 0), (1.4, -46))), .08, -13)), 2300, 1), 1.2, -15, 1300, .04)[:int(2.4 * SR)], -19, top=-3)
    return r
@make
def neuzen():
    # The same short happy question every time (down, up, higher still), but asked by somebody else.
    def vraag(seed, f0, forms, i, shape=lambda x: x, air_=.05, tilt=.4):
        j = (1., 1.13)[i]; L = []; a = 0.
        for n, (d, u, v) in enumerate(((.13, 1.05, .95), (.11, .92, .98), (.27, 1.05, 1.5)) if i == 0 else ((.10, .95, 1.), (.10, 1.08, 1.02), (.10, .95, .98), (.26, 1.1, 1.55))): L.append((shape(voice(((0, f0 * j * u), (d, f0 * j * v)), d, f"{seed}{i}{n}", forms[n % len(forms)], tilt, air_) * env(d, (0, -20), (.02, 0), (d * .7, -1), (d, -36))), a, -3 * (n == 1))); a += d + .025
        return mix(*L), a
    fin = lambda x: near(low(x, 2500, 1), .25, -19); y = []
    for i in range(2): v, a = vraag("zh", 150, (OH, AH), i); snap = mix((knock(230, .05, f"zs{i}", 1500), 0, 0), (peak(tooth(.03, 600, 2400, f"zt{i}", (0, -6), (.004, 0), (.03, -30))), 0, -7)); y.append(fin(mix((snap, 0, -3), (snap, .11, -5), (peak(v), .2, 0), *[(peak(drop(f, .025, 2.)), .24 + a * u, -8) for f, u in ((420, .1), (560, .35), (480, .6), (700, .85), (620, 1.05))])))
    r = give("zoef_haai", y, -23); y = []
    for i in range(2):
        d = .72; t = T(d); f = np.interp(t, (0, .15, .3, .42, d), ((205, 235, 200, 215, 330), (220, 205, 245, 215, 345))[i]) * (1 + .02 * np.sin(2 * np.pi * 11 * t)); ph = 2 * np.pi * np.cumsum(f) / SR; z = sum(np.sin(k * ph) * k ** -.8 for k in range(1, 14)) * (1 + .5 * np.sin(2 * np.pi * 27 * t)) * env(d, (0, -30), (.05, 0), (.14, -2), (.17, -14), (.2, -1), (.36, -2), (.39, -14), (.42, 0), (.62, -2), (d, -40)); y.append(fin(low(bell(z, 800, 6, 1.), 2000, 1)))
    r += give("zoef_bij", y, -24); y = []
    for i in range(2): v, a = vraag("zd", 118, (AH, OH), i, air_=.16, tilt=.3); y.append(fin(mix((peak(v), 0, 0), (peak(purr(a, 29, f"zp{i}", ((130, 1.), (260, .8), (520, .4)), .3)[:int(a * SR)] * env(a, (0, -26), (.1, 0), (a, -34))), 0, -9), (peak(tooth(.3, 300, 1400, f"zq{i}", (0, -30), (.04, 0), (.3, -44))), a, -8))))
    r += give("zoef_draak", y, -23); y = []
    for i in range(2):
        L = []; a = 0.
        for n, (m, d) in enumerate(((0, .09), (7, .07), (4, .09), (12, .2)) if i == 0 else ((4, .07), (0, .07), (4, .07), (7, .08), (14, .2))): q_ = T(d); f = C(m - 5); z = np.tanh(2.5 * np.sin(2 * np.pi * f * q_ * (1 + (.25 * q_ / d if d > .15 else 0)))) * (1 + .4 * np.sign(np.sin(2 * np.pi * 60 * q_))); L.append((peak(low(z, 1500, 2)) * env(d, (0, -20), (.006, 0), (d - .02, -2), (d, -36)), a, -2 * (n % 2))); a += d + .02
        y.append(fin(bell(mix(*L), 900, 5, .8)))
    r += give("zoef_robot", y, -24); y = []
    for i in range(2):
        b = lambda n, k: tuned(.8, C(n), ((1, 0, .7, .001), (2.76, -14, .3, 0), (5.4, -24, .1, 0)), .001, f"zi{k}"); d = .3; sl = peak(band(noise(d, f"zj{i}"), 350, 1900, 1) * np.clip(1 + .9 * np.sin(2 * np.pi * np.cumsum(np.interp(T(d), (0, d), (24, 42))) / SR), .05, 2) * env(d, (0, -26), (.08, 0), (d * .85, -2), (d, -36)))
        y.append(fin(mix(*[(peak(b(n, k)), .1 * k, -3) for k, n in enumerate(((12, 16, 19), (19, 16, 24))[i])], (sl, .36, -1), (peak(drop(420, .03, 2.2)), .67, -4))))
    return r + give("zoef_ijs", y, -23)
if __name__ == "__main__":
    for n in sys.argv[1:] or ALL: print(n, len(ALL[n]()))
