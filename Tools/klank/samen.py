# Four small sounds for playing together, asked for in notes/samen.md.
from maak5 import *
import vragen
def give(key, sounds, lufs):
    for i, s in enumerate(sounds): k = key + (f"_{i + 1}" if i else ""); save(k, s, lufs); r = save(k, s, lufs, sr=24000, where=vragen.GIVE); print(k, round(len(r[1]) / SR, 2), "s", round(loud(r[1])[0], 1), "LUFS")
bar = lambda k, s=1., d=0: modes(s, note(k - 12), BAR, .004, f"sa{k}")
give("samen_erbij", [hall(low(mix((bar(0), 0, -3), (bar(4), .11, -2), (bar(7), .22, -1), (bar(12, 1.4), .36, 0), (modes(.8, note(24), GLASS, .003, "se"), .36, -17)), 5000, 1), 1.2, -14, 3800)], -18)
give("samen_weg", [hall(low(mix((bar(7), 0, -1), (bar(4, 1.4), .17, -2)), 3200, 1), 1.2, -14, 3000)], -21)
c = high(raw("klap_applaus"), 200, 1); clap = lambda t, f: low(part(c, t - .003, t + .075, .0008, .04), 4200, 2)
give("samen_highfive", [hall(mix((peak(clap(t, 0)), 0, 0), (knock(210 * q, .07, i, 1800), 0, -5), (modes(.7, note(12 + k), GLASS, .003, i), .05, -16), (modes(.7, note(16 + k), GLASS, .003, i + 9), .10, -17)), .5, -17, 3600) for i, (t, q, k) in enumerate(((.32, 1., 0), (.68, .92, 0), (1.02, 1.08, 3)))], -17)
u = lambda f, s: _fluit(s, f * .97, f, -30)
from maak3 import _fluit
give("samen_roep", [hall(low(mix((_fluit(.22, 640, 660, -30), 0, -1), (_fluit(.34, 540, 520, -30), .24, 0), (modes(.6, 1318.5, BAR, .004, "sr"), 0, -14), (modes(.8, 1046.5, BAR, .004, "ss"), .24, -14)), 2600, 1), .8, -14, 2400)], -19)
