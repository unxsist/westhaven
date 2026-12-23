# The old sounds that stay: the sharp ones rounder and softer, the loops that jumped at their join laid round anew.
from maak3 import *
ALL = {}
def make(f): ALL[f.__name__] = f; return f
def rounder(key, hz, d, room=None): x = low(old(key), hz, 2); x = hall(x, *room) if room else x; return save(key, x, loud(old(key))[0] - d, -1.5)
@make
def ronder(): return [rounder(*a) for a in (("dino_roar", 2200, 4.), ("dino_glad", 2600, 2.), ("dino_song", 2600, 2.), ("dino_screech", 3000, 5.), ("dino_peep", 3500, 4.), ("dino_chirp", 3500, 3.), ("dino_bellow", 3000, 2.),
    ("warn_beep", 2200, 9., (.5, -17, 2200)), ("radio_beep", 2400, 6.), ("sonar_ping", 2600, 5.), ("rooster_crow", 3600, 6., (.9, -14, 2600)), ("elephant", 3200, 5., (1., -14, 2400)), ("whale_song", 2500, 3.), ("dolphin", 4500, 4.), ("parrot", 4000, 5.),
    ("kids_scream", 4200, 5.), ("stadium_roar", 4500, 2.), ("stadium_ooh", 4500, 1.5), ("hohoho", 4500, 1.5), ("level_up", 6000, 2.), ("fanfare_hero", 6500, 1.), ("church_bell", 3800, 3., (2., -14, 2400)), ("ship_bell", 4200, 5., (1.2, -14, 3000)),
    ("fair_bell", 4500, 5., (.8, -15, 3200)), ("door_slide", 5000, 1.), ("parachute_open", 4500, 2.), ("dragon_snore", 3500, 2.), ("post_clang", 3800, 2.), ("gate_creak", 3600, 2.), ("photo_click", 4500, 2.), ("camera_flash", 4500, 2.), ("palm_fall", 5500, 1.), ("coaster_clack", 4200, 1.))]
def anew(key, s, grain, dense, d=0., hz=9000, hp=60, plus=None, src=None):
    x = high(src if src is not None else old(key), hp, 1); y = dull(peak(texture(x, s, grain, dense, key + "r")), hz)
    if plus is not None: y = y + plus * np.abs(y).max()
    return save(key, y, loud(old(key))[0] - d, -1.5, circle=True)
@make
def rond():
    return [anew("snow_wind", 16., 2., 4, 4., 3500, plus=.5 * peak(steady(90, 900, 16., "snw", -4, 1)) * np.clip(1 + .4 * slow(16., .3, "snw1"), .2, 2)), anew("fair_crowd", 20., 2.8, 3, 4., 5500), anew("crop_rustle", 6., .28, 6, 6., 5000), anew("under_water", 16., 2., 4, 0., 900, 30),
        anew("volcano_rumble", 12., 1.6, 4, 0., 900, 24), anew("harbour_bells", 24., 5., 3, 1., 5000, 90), anew("jungle_ambience", 24., 3.2, 3, 5., 5500, 90), anew("road_roll", 8., .5, 5, 0., 1800, 45), anew("lift_hum", 8., 1.2, 4, 0., 2500, 30), anew("wind_gusts", 20., 2.4, 3, 0., 3500),
        anew("rain_light", 20., 1.5, 4, 0., 7000), anew("rain_heavy", 16., 1.3, 4, 0., 5500), anew("crowd_murmur", 24., 3.4, 3, 0., 5500, 120), anew("city_hum", 24., 3., 3, 2., 5000), anew("boat_motor", 4., .5, 5, 0., 2600, 40), anew("water_hose", 6., .6, 5, 1., 5500)]
@make
def raket():
    x = low(high(raw("raket_start"), 26, 1), 4200, 1)[int(.3 * SR):int(5. * SR)]; crackle = [part(band(x, 500, 5000, 1), t, t + .1, .001, .06) for t in onsets(high(x, 500), .07, 4)[:30]]; s = 12.; y = peak(texture(x, s, 1.1, 5, "rk")) * np.clip(1 + .12 * slow(s, 7., "rk1"), .5, 1.6)
    if crackle: y = y + .16 * peak(sprinkle(crackle, s, 150, None, "rkc", (.5, 1.1), 6, loop=True))
    h = low(raw("heli_dicht"), 2600, 1); import maak3; r = [save("rocket_roar", y, -15.5, -1.5, circle=True)]
    b = level(low(h, 400, 1), .005); f = np.abs(np.fft.rfft(b - b.mean(), 1 << 15)); hz = np.fft.rfftfreq(1 << 15, .005); m = (hz > 4) & (hz < 25); rate = hz[m][f[m].argmax()]; return r + [save("heli_rotor", loop(h, int(rate * 4) / rate, .08), -18, -1.5, circle=True)]
