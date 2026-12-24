"""The herds and the small ones of the new land: zebra, giraf, leeuw (leeuwin, leeuwwelp), stokstaart, konijn, krokodil, aap. One maker, and a card for each of them.
Build with kudde:<name>. 1 unit is S metres; it looks at -Y, its left is +X."""
from dierkit import *  # noqa: F401,F403

WHITE, NOSE = (.98, .955, .90), (.060, .048, .048)


def near(P, c, r0, r1):
    return 1 - ramp(np.linalg.norm(P - np.float32(c), axis=1), r0, r1)


class K:
    """What a coat may ask about a place on the skin."""

    def __init__(self, B, P, N, ex, tip):
        H = B.head
        self.P, self.N, self.B, self.H = P, N, B, H
        self.t, self.h = place(B, P)
        self.lg = B.legs(P)
        self.s, self.z = H.local(P)
        self.ear = ears(B, P)
        self.head = np.maximum(ramp(self.s, -.05, .02) * (H(P) < .09), 0) * (1 - self.ear)
        self.y, self.zz, self.x = P[:, 1], P[:, 2], np.abs(P[:, 0])
        self.front = ramp(N @ H.f.astype(F), .25, .65)
        self.eye = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)


# ================================================================ the coats
def zebra(o, k, w):
    P = k.P
    o["rgb"][:] = lin((.965, .945, .90))
    # Round the trunk they stand up, over the rump they bend back, down the legs they lie flat, on the face they are fine.
    bend = ramp(k.y, .22, .62)
    a = P[:, 1] * (1 - .55 * bend) - P[:, 2] * 1.05 * bend + F(.030) * NOISE.fbm(P * F((2.2, 2.2, 2.2)), 3)
    trunk_ = np.sin(a * F(2 * np.pi / .112))
    neck = np.sin((P[:, 1] * F(.62) - P[:, 2] * F(.70) + F(.020) * NOISE.fbm(P * F(3), 2)) * F(2 * np.pi / .088))
    legs_ = np.sin((P[:, 2] + F(.22) * P[:, 1] + F(.012) * NOISE.fbm(P * F(6), 2)) * F(2 * np.pi / .074))
    fine = np.sin((k.s * F(1.) + k.x * F(1.5) + F(.010) * NOISE.fbm(P * F(9), 2)) * F(2 * np.pi / .040))
    up = ramp(-P[:, 1], .30, .42) * (1 - k.head)
    q = trunk_ * (1 - up) + neck * up
    q = q * (1 - k.lg) + legs_ * k.lg
    q = q * (1 - k.head) + fine * k.head
    m = ramp(q + .22 * NOISE.fbm(P * F(5) + 3, 2), .02, .20) * (1 - .9 * ramp(-k.h, .72, .95) * (1 - k.lg) * (1 - k.head))
    mixc(o, (.075, .062, .060), .97 * m * (1 - k.ear))
    mixc(o, (.085, .070, .068), .95 * k.head * ramp(k.s, .28, .35))                                 # a velvet nose
    mixc(o, WHITE, k.ear * k.front)
    mixc(o, (.085, .07, .07), .9 * k.ear * (1 - k.front) * ramp(np.sin(k.z * 60), .0, .5))


def giraf(o, k, w):
    P = k.P
    o["rgb"][:] = lin((.93, .82, .62))
    d, num = CELLS((P * F((1, 1, 1)) + F(.020) * np.stack([NOISE.fbm(P * F(6) + i * 7, 2) for i in range(3)], 1)) * F(7.2))[:2]
    spot = ramp(d, .10, .20) * (1 - ramp(.52 - P[:, 2], .0, .22) * k.lg) * (1 - k.head * (.45 + .50 * ramp(k.s, .02, .12))) * (1 - ramp(-k.h, .80, .98) * (1 - k.lg))
    mixc(o, (.60, .335, .155), .96 * spot * (.80 + .20 * num))
    mixc(o, (.42, .22, .10), .35 * spot * ramp(d, .30, .55))
    mixc(o, (.74, .55, .36), .6 * k.head * ramp(k.z, .03, .07))
    mixc(o, WHITE, .75 * k.head * ramp(-k.z, .005, .035))
    mixc(o, (.44, .30, .23), .70 * k.head * ramp(k.s + .012 * w, .185, .240))
    mixc(o, WHITE, .9 * k.ear * k.front)


def leeuw(o, k, w, male=True, kid=False):
    P = k.P
    gold = (.86, .66, .40) if not kid else (.90, .73, .49)
    o["rgb"][:] = lin(gold)
    mixc(o, (.96, .88, .74), .8 * ramp(-k.h + .25 * w, .35, .85) * (1 - k.lg))
    mixc(o, (.74, .52, .30), .4 * ramp(k.h + .3 * w, .6, 1.1) * (1 - k.head))
    mixc(o, WHITE, .92 * k.head * ramp(-k.z + .012 * w, .022, .044) * ramp(k.s, .06, .12))
    mixc(o, WHITE, .7 * k.head * np.exp(-((k.eye - .040) / .012) ** 2) * ramp(-k.z, -.075, -.045))
    mixc(o, (.70, .46, .27), .55 * k.head * np.exp(-(k.x / .034) ** 2) * ramp(k.s, .04, .10) * ramp(k.z, .0, .03))
    if kid:                                                                                        # spots that it will lose
        d, num = CELLS(P * F(17))[:2]
        mixc(o, (.66, .46, .27), .55 * ramp(d, .34, .50) * (num > .45) * ramp(k.h + k.lg, .0, .3) * (1 - k.ear))
    if male:
        far = np.maximum(ramp(-k.y, .30, .44) * ramp(k.zz, .66, .80), 0) * (1 - k.lg)
        rnd = ramp(np.abs(k.s + .02) * 0 + ramp(k.s, -.30, .02), .2, .9)
        mane = np.maximum(far * (1 - ramp(k.s, .000, .040)), 0) * (1 - k.ear * .4)
        mixc(o, (.52, .27, .115), .96 * mane)
        mixc(o, (.30, .145, .070), .75 * mane * ramp(-k.zz + .10 * w, -.92, -.76))
        mixc(o, (.70, .42, .18), .6 * mane * rnd * ramp(k.z, .03, .10))
    y1 = k.B.trunk.y.max()
    mixc(o, (.34, .18, .09), .94 * ramp(k.y + .02 * w, y1 - .25, y1 - .19))
    mixc(o, (.20, .12, .08), .85 * k.ear * (1 - k.front) * ramp(k.z, .10, .14))
    mixc(o, (.95, .85, .70), .80 * k.ear * k.front)


def stokstaart(o, k, w):
    o["rgb"][:] = lin((.70, .57, .43))
    mixc(o, (.93, .86, .75), .85 * ramp(-k.h + .2 * w, .2, .8) * (1 - k.lg))
    bands = ramp(np.sin((k.y + .015 * w) * F(2 * np.pi / .125)), .25, .75) * ramp(k.y, -.06, .10) * ramp(k.h, .15, .5) * (1 - k.lg)
    mixc(o, (.40, .28, .19), .60 * bands)
    y1 = k.B.trunk.y.max()
    mixc(o, (.12, .085, .07), .95 * ramp(k.y, y1 - .20, y1 - .12))
    mixc(o, (.93, .87, .78), .85 * k.head * ramp(-k.z + .010 * w, -.030, .010))
    mixc(o, (.13, .085, .070), .96 * (1 - ramp(k.eye * (1 + .35 * ramp(k.z, .05, .09)), .040, .056)) * k.head)      # spectacles
    mixc(o, (.13, .09, .07), .92 * k.ear)


def konijn(o, k, w):
    o["rgb"][:] = lin((.62, .47, .34))
    o["rgb"] *= (1 + .20 * NOISE.fbm(k.P * F(40), 2))[:, None]
    mixc(o, (.97, .95, .91), .92 * ramp(-k.h + .2 * w, .45, .85) * (1 - k.lg))
    y1 = k.B.trunk.y.max()
    mixc(o, WHITE, .97 * ramp(k.y, y1 - .10, y1 - .05))
    mixc(o, (.86, .74, .60), .6 * k.head * np.exp(-((k.eye - .062) / .012) ** 2))
    mixc(o, WHITE, .85 * k.head * ramp(-k.z + .010 * w, .045, .070))
    mixc(o, WHITE, .7 * k.head * np.exp(-(k.x / .020) ** 2) * ramp(k.s, .12, .16))
    mixc(o, (.97, .78, .72), .85 * k.ear * ramp(k.front, .55, .90))
    mixc(o, (.35, .25, .18), .6 * k.ear * (1 - k.front) * ramp(k.z, .22, .30))


def krokodil(o, k, w):
    P = k.P
    d, num = CELLS(P * F((13, 9, 13)))[:2]
    o["rgb"][:] = lin((.36, .50, .22))
    o["rgb"] *= (.78 + .30 * num)[:, None]
    mixc(o, (.22, .33, .14), .7 * (1 - ramp(d, .02, .12)))
    mixc(o, (.24, .36, .15), .55 * ramp(np.sin((k.y + .03 * w) * F(2 * np.pi / .36)), .1, .7) * ramp(k.h, .0, .5))
    mixc(o, (.93, .90, .66), .92 * ramp(-k.h + .12 * w, .30, .62) * (1 - k.lg * .6))
    mixc(o, (.93, .90, .66), .85 * k.head * ramp(-k.z + .008 * w, .022, .040))
    mixc(o, (.18, .26, .12), .8 * k.head * near(P, k.H.world(0, .60, .03), .03, .06))


def aap(o, k, w):
    o["rgb"][:] = lin((.36, .235, .15))
    mixc(o, (.60, .43, .28), .8 * ramp(-k.h + .2 * w, .3, .85) * (1 - k.lg))
    mixc(o, (.20, .125, .085), .6 * k.lg * ramp(.40 - k.zz, .0, .2))
    face = np.maximum(near(k.P, k.H.world(.045, .13, .03), .055, .072), near(k.P, k.H.world(-.045, .13, .03), .055, .072))
    face = np.maximum(face, near(k.P, k.H.world(0, .16, -.035), .070, .090)) * k.head
    mixc(o, (.93, .74, .58), .96 * face)
    mixc(o, (.86, .56, .46), .5 * near(k.P, k.H.world(.075, .13, -.030), .012, .040) + .5 * near(k.P, k.H.world(-.075, .13, -.030), .012, .040))
    mixc(o, (.93, .74, .58), .95 * k.ear * k.front)


# ================================================================ the cards. Trunk (y, z, half width, up, down) from the tail on; head (s, half width, top, bottom) from the back of the skull on.
CARDS = {}
CARDS["zebra"] = dict(
    S=1.14, coat=zebra, pitch=-34, sq=2.2, at=(0, -.690, 1.62), hoof=(False, (.10, .085, .08), (.20, .17, .15)),
    trunk=[(.98, .80, .012, .012, .012), (.94, .88, .020, .020, .020), (.88, 1.02, .030, .030, .030), (.82, 1.12, .050, .045, .050), (.70, 1.12, .130, .100, .140), (.52, 1.10, .188, .138, .225), (.18, 1.05, .198, .130, .240), (-.14, 1.06, .188, .150, .250), (-.34, 1.12, .146, .172, .215), (-.47, 1.24, .106, .146, .165), (-.58, 1.40, .086, .118, .125), (-.655, 1.53, .078, .098, .098), (-.69, 1.60, .076, .090, .088)],
    rows=[(-.150, .026, .040, -.030), (-.125, .060, .074, -.066), (-.07, .086, .100, -.100), (.02, .096, .098, -.116), (.10, .088, .082, -.114), (.18, .068, .066, -.092), (.26, .055, .054, -.072), (.33, .054, .044, -.066), (.385, .046, .026, -.058), (.415, .024, .004, -.040)],
    ex=(.070, .100, .038, .0285), J=(.06, -.060), line=[(-.1, -.036), (.08, -.046), (.18, -.050), (.28, -.044), (.36, -.040), (.45, -.036)], gape=9,
    back=[("hips", (.52, 1.10)), ("tail1", (.82, 1.10)), ("tail2", (.89, .98))], spine=[("back", (.17, 1.07)), ("chest", (-.15, 1.07)), ("neck1", (-.40, 1.17)), ("neck2", (-.565, 1.37))],
    hind=[(.120, .54, .98), (.140, .39, .72), (.122, .60, .440), (.120, .55, .115), (.120, .525, .0)], fore=[(.115, -.20, .98), (.130, -.13, .72), (.116, -.17, .400), (.114, -.17, .110), (.114, -.195, .0)],
    hr=[.145, .086, .040, .036, .038], fr=[.108, .066, .040, .036, .038], thigh=(.095, .165, .190), upper=(.072, .100, .145),
    ear=((.058, -.040, .070), (.105, -.085, .235), .042, .012, 1.8, .60), snout=(.380, -.004, (.046, .026, .034), (.012, .010, .010), .026),
    eye=dict(look=68, up=3, iris=(.12, .07, .04), lid=(.10, .08, .08)), hair=(.012, .010, .0055), mane=.095, tail=.20, fine=17., locks=500, least=.045, wide=(.0025, .0060))
CARDS["giraf"] = dict(
    S=2.05, coat=giraf, pitch=-24, sq=2.1, at=(0, -.690, 2.185), hoof=(True, (.24, .17, .12), (.36, .27, .20)), voxel=.0060,
    trunk=[(.74, .80, .008, .008, .008), (.71, .88, .010, .010, .010), (.66, 1.02, .018, .018, .018), (.60, 1.12, .040, .038, .040), (.52, 1.13, .100, .080, .110), (.36, 1.14, .150, .115, .190), (.10, 1.20, .165, .125, .225), (-.12, 1.27, .158, .150, .240), (-.27, 1.39, .118, .150, .190), (-.38, 1.55, .082, .105, .125), (-.48, 1.74, .064, .080, .088), (-.565, 1.92, .056, .066, .070), (-.640, 2.08, .052, .058, .060), (-.680, 2.16, .050, .054, .056)],
    rows=[(-.114, .018, .026, -.024), (-.096, .046, .050, -.048), (-.05, .066, .068, -.066), (.01, .078, .068, -.076), (.07, .070, .056, -.072), (.13, .054, .042, -.062), (.18, .049, .034, -.058), (.222, .052, .029, -.058), (.254, .048, .018, -.052), (.274, .028, -.002, -.038)],
    ex=(.0600, .055, .024, .0265), J=(.105, -.040), line=[(-.08, -.030), (.10, -.036), (.15, -.037), (.20, -.033), (.25, -.030), (.30, -.028)], gape=7,
    back=[("hips", (.38, 1.14)), ("tail1", (.60, 1.10)), ("tail2", (.66, 1.00))], spine=[("back", (.10, 1.19)), ("chest", (-.12, 1.26)), ("neck1", (-.30, 1.43)), ("neck2", (-.41, 1.62)), ("neck3", (-.51, 1.81)), ("neck4", (-.60, 2.00))],
    hind=[(.095, .40, 1.00), (.110, .28, .74), (.094, .43, .440), (.092, .395, .105), (.092, .375, .0)], fore=[(.095, -.17, 1.06), (.106, -.11, .78), (.094, -.145, .420), (.092, -.145, .105), (.092, -.168, .0)],
    hr=[.110, .068, .029, .026, .029], fr=[.092, .058, .029, .026, .029], thigh=(.074, .125, .160), upper=(.062, .090, .140),
    ear=((.044, -.030, .032), (.150, -.050, .066), .028, .008, 1.9, .60), snout=(.250, -.004, (.038, .015, .022), (.0085, .008, .007), .020),
    eye=dict(look=62, up=2, iris=(.12, .07, .035), lid=(.50, .33, .20)), lash=.030, hair=(.0060, .0055, .0030), mane=.030, tail=.10, fine=18., locks=260, least=.045, wide=(.003, .007), horns="giraf")
CAT = dict(sq=2.1, nose_fur=True, nose_far=1.25, J=(.07, -.052), line=[(-.1, -.034), (.06, -.040), (.12, -.052), (.17, -.054), (.22, -.044), (.28, -.042)], gape=12)
CARDS["leeuw"] = dict(CAT, S=1.02, coat=leeuw, pitch=-6, at=(0, -.660, 1.100), paw=True,
    trunk=[(1.42, .455, .010, .010, .010), (1.38, .455, .034, .034, .034), (1.32, .46, .050, .050, .050), (1.25, .475, .044, .044, .044), (1.17, .505, .022, .022, .022), (.98, .66, .024, .024, .024), (.84, .80, .034, .034, .036), (.76, .86, .066, .060, .070), (.62, .885, .130, .110, .155), (.40, .88, .162, .124, .200), (.05, .87, .172, .130, .222), (-.22, .89, .186, .158, .250), (-.42, .95, .156, .156, .206), (-.55, 1.02, .124, .136, .155), (-.63, 1.07, .116, .124, .130)],
    rows=[(-.170, .030, .040, -.036), (-.150, .076, .084, -.076), (-.095, .122, .122, -.112), (-.01, .148, .136, -.128), (.06, .144, .118, -.126), (.12, .118, .084, -.116), (.175, .103, .062, -.108), (.215, .095, .046, -.099), (.243, .072, .022, -.080), (.258, .032, .002, -.054)],
    ex=(.072, .124, .040, .0250),
    back=[("hips", (.52, .88)), ("tail1", (.80, .82)), ("tail2", (.96, .68)), ("tail3", (1.14, .53))], spine=[("back", (.20, .875)), ("chest", (-.14, .88)), ("neck1", (-.38, .935)), ("neck2", (-.53, 1.00))],
    hind=[(.115, .52, .78), (.140, .38, .52), (.122, .60, .245), (.122, .55, .0)], fore=[(.118, -.23, .78), (.135, -.16, .48), (.122, -.22, .190), (.122, -.255, .0)],
    hr=[.136, .088, .056, .086], fr=[.114, .082, .062, .092], thigh=(.094, .160, .175), upper=(.080, .112, .150),
    ear=((.096, -.030, .086), (.140, -.052, .158), .042, .013, 3.0, .50), lip=.046, snout=(.236, .012, (.043, .020, .025), (.010, .009, .008), .019, (.42, .20, .18)),
    eye=dict(look=34, up=8, iris=(.86, .56, .14), lid=(.40, .27, .16), pupil=.52), hair=(.016, .013, .0065), lion=.17, tail=.075, tuft=.022, fine=17., locks=7000, least=.040, wide=(.0018, .0046), long_=(.95, 1.30), whisk=True)
CARDS["leeuwin"] = dict(CARDS["leeuw"], S=.95, coat=lambda o, k, w: leeuw(o, k, w, False), lion=0., locks=300)
CARDS["leeuwwelp"] = dict(CAT, S=.50, coat=lambda o, k, w: leeuw(o, k, w, False, True), pitch=-4, at=(0, -.500, 1.060), paw=True, big=1.12,
    trunk=[(1.12, .52, .028, .028, .028), (1.02, .54, .030, .030, .030), (.88, .62, .028, .028, .028), (.72, .76, .040, .040, .042), (.62, .82, .078, .070, .084), (.48, .84, .140, .115, .160), (.24, .84, .165, .130, .195), (-.04, .84, .168, .142, .205), (-.24, .88, .152, .150, .190), (-.37, .95, .130, .136, .155), (-.46, 1.01, .120, .124, .130)],
    rows=[(-.190, .034, .050, -.044), (-.165, .088, .104, -.088), (-.10, .145, .156, -.130), (-.01, .182, .176, -.150), (.07, .178, .146, -.146), (.125, .136, .094, -.126), (.165, .098, .062, -.108), (.200, .080, .042, -.094), (.224, .056, .018, -.074), (.238, .024, .000, -.052)],
    ex=(.090, .124, .038, .0330),
    back=[("hips", (.40, .84)), ("tail1", (.66, .79)), ("tail2", (.80, .69)), ("tail3", (.96, .58))], spine=[("back", (.14, .84)), ("chest", (-.10, .85)), ("neck1", (-.28, .90)), ("neck2", (-.40, .97))],
    hind=[(.115, .42, .74), (.140, .31, .50), (.125, .48, .235), (.125, .44, .0)], fore=[(.118, -.16, .74), (.135, -.10, .46), (.125, -.15, .185), (.125, -.185, .0)],
    hr=[.120, .084, .058, .086], fr=[.100, .074, .060, .086], thigh=(.080, .130, .150), upper=(.066, .090, .120),
    ear=((.116, -.030, .116), (.180, -.050, .220), .066, .016, 2.6, .50), snout=(.216, .010, (.032, .016, .020), (.008, .008, .006), .014, (.55, .28, .26)),
    eye=dict(look=34, up=8, iris=(.45, .62, .80), lid=(.42, .30, .19), pupil=.62), hair=(.034, .028, .012), tail=.06, tuft=.030, fine=9., locks=0, least=.05, wide=(.003, .007), whisk=True)
CARDS["stokstaart"] = dict(S=.30, nose_fur=True, nose_far=1.4, coat=stokstaart, pitch=-6, sq=2.1, at=(0, -.470, .860), paw=True, gape=9,
    trunk=[(1.10, .36, .012, .012, .012), (1.00, .38, .024, .024, .024), (.80, .45, .034, .034, .034), (.62, .54, .050, .048, .052), (.50, .58, .092, .080, .100), (.34, .60, .122, .100, .135), (.08, .61, .122, .100, .135), (-.14, .63, .108, .098, .125), (-.28, .69, .086, .088, .100), (-.38, .77, .076, .080, .084), (-.44, .82, .074, .076, .078)],
    rows=[(-.150, .024, .034, -.032), (-.130, .062, .070, -.062), (-.07, .098, .100, -.092), (.00, .112, .104, -.098), (.06, .098, .080, -.090), (.12, .064, .048, -.070), (.17, .042, .026, -.054), (.205, .028, .010, -.044), (.224, .014, -.002, -.032)],
    ex=(.062, .078, .036, .0200), J=(.05, -.044), line=[(-.1, -.028), (.05, -.034), (.10, -.040), (.15, -.040), (.20, -.032), (.25, -.030)],
    back=[("hips", (.40, .59)), ("tail1", (.62, .54)), ("tail2", (.80, .45)), ("tail3", (.98, .38))], spine=[("back", (.14, .605)), ("chest", (-.09, .625)), ("neck1", (-.25, .67)), ("neck2", (-.36, .75))],
    hind=[(.080, .40, .52), (.100, .28, .34), (.088, .44, .165), (.088, .38, .0)], fore=[(.078, -.13, .54), (.092, -.07, .34), (.082, -.12, .140), (.082, -.145, .0)],
    hr=[.080, .052, .032, .044], fr=[.062, .040, .030, .040], thigh=(.052, .090, .100), upper=(.042, .062, .085),
    ear=((.092, -.030, .030), (.124, -.042, .070), .032, .010, 3.0, .50), snout=(.206, -.004, (.020, .014, .015), (.005, .006, .004), .009),
    eye=dict(look=40, up=6, iris=(.20, .11, .05), lid=(.13, .09, .07), pupil=.70), hair=(.036, .030, .012), tail=.05, fine=9., locks=0, least=.05, wide=(.003, .007))
CARDS["konijn"] = dict(S=.30, coat=konijn, pitch=-8, sq=2.0, at=(0, -.335, .700), paw=True, gape=3,
    trunk=[(.66, .50, .040, .040, .040), (.61, .52, .075, .075, .075), (.54, .52, .088, .088, .085), (.46, .50, .130, .115, .130), (.30, .50, .190, .165, .200), (.06, .50, .200, .172, .205), (-.12, .525, .172, .152, .185), (-.23, .575, .138, .134, .150), (-.300, .630, .122, .122, .126), (-.330, .672, .118, .118, .120)],
    rows=[(-.160, .030, .040, -.038), (-.138, .070, .080, -.074), (-.08, .112, .122, -.110), (.00, .132, .134, -.122), (.07, .124, .114, -.120), (.12, .102, .084, -.106), (.152, .082, .056, -.090), (.174, .056, .030, -.070), (.187, .026, .006, -.048)],
    ex=(.113, .074, .042, .0360), J=(.105, -.066), line=[(-.1, -.050), (.05, -.056), (.10, -.060), (.14, -.058), (.175, -.050), (.21, -.048)],
    back=[("hips", (.36, .50)), ("tail1", (.54, .52)), ("tail2", (.61, .52))], spine=[("back", (.12, .50)), ("chest", (-.09, .515)), ("neck1", (-.20, .56)), ("neck2", (-.285, .625))],
    hind=[(.110, .34, .40), (.140, .19, .235), (.128, .40, .110), (.128, .28, .0)], fore=[(.082, -.12, .42), (.094, -.07, .24), (.086, -.12, .095), (.086, -.15, .0)],
    hr=[.120, .080, .044, .056], fr=[.070, .044, .034, .046], thigh=(.085, .130, .130), upper=(.050, .070, .085),
    ear=((.058, -.060, .096), (.112, -.130, .430), .046, .013, 2.6, .50), snout=(.180, .004, (.022, .014, .015), (.005, .005, .004), .009, (.80, .46, .44)), nose_fur=True,
    oor=.12, eye_far=1.5, hill=.05, eye=dict(look=48, up=6, iris=(.11, .055, .030), lid=(.20, .13, .09), pupil=.74), hair=(.046, .040, .014), tail=.075, fine=9., locks=0, least=.05, wide=(.003, .007), whisk=True)
CARDS["krokodil"] = dict(S=1.0, coat=krokodil, pitch=0, sq=2.6, at=(0, -1.020, .330), paw=True, gape=10, scales=True, voxel=.0066,
    trunk=[(2.30, .10, .012, .020, .012), (2.05, .13, .030, .050, .034), (1.70, .17, .056, .075, .060), (1.30, .21, .092, .095, .092), (.95, .25, .140, .110, .130), (.60, .28, .200, .125, .165), (.20, .29, .240, .135, .180), (-.20, .29, .235, .135, .180), (-.52, .30, .190, .130, .160), (-.78, .32, .160, .120, .135), (-.96, .33, .150, .108, .120)],
    rows=[(-.120, .120, .085, -.090), (-.02, .165, .100, -.110), (.08, .165, .090, -.108), (.16, .130, .058, -.092), (.26, .105, .040, -.076), (.40, .092, .032, -.066), (.52, .090, .034, -.062), (.60, .086, .040, -.058), (.655, .060, .024, -.046), (.675, .030, .004, -.030)],
    ex=(.092, .075, .108, .0300), J=(-.02, -.030), line=[(-.12, -.014), (.02, -.022), (.14, -.040), (.26, -.030), (.40, -.020), (.52, -.032), (.62, -.018), (.74, -.014)],
    back=[("hips", (.62, .28)), ("tail1", (1.00, .245)), ("tail2", (1.32, .205)), ("tail3", (1.65, .175)), ("tail4", (1.98, .140))], spine=[("back", (.20, .29)), ("chest", (-.24, .29)), ("neck1", (-.62, .31)), ("neck2", (-.84, .325))],
    hind=[(.200, .62, .24), (.330, .55, .185), (.320, .70, .085), (.345, .64, .0)], fore=[(.180, -.40, .24), (.300, -.34, .180), (.290, -.44, .080), (.310, -.47, .0)],
    hr=[.090, .064, .044, .062], fr=[.074, .054, .040, .056], thigh=(.095, .130, .080), upper=(.080, .100, .070), brow=True, teeth=True,
    snout=None, eye=dict(look=48, up=14, iris=(.93, .74, .16), lid=(.30, .42, .18), pupil=.52, slit=1.), hair=None)
CARDS["aap"] = dict(S=.46, nose_fur=True, nose_far=1.7, eye_far=1.32, coat=aap, pitch=-2, sq=2.0, at=(0, -.470, 1.030), paw=True, gape=10, grip=True,
    trunk=[(1.02, 1.30, .020, .020, .020), (1.10, 1.14, .024, .024, .024), (1.10, .96, .027, .027, .027), (.98, .82, .030, .030, .030), (.78, .78, .036, .036, .038), (.60, .80, .070, .062, .075), (.44, .82, .125, .105, .135), (.18, .83, .140, .115, .155), (-.08, .85, .150, .130, .170), (-.25, .90, .122, .122, .145), (-.36, .96, .098, .104, .108), (-.42, 1.00, .092, .096, .096)],
    rows=[(-.180, .036, .050, -.044), (-.155, .090, .106, -.088), (-.09, .142, .160, -.128), (.00, .165, .172, -.142), (.07, .154, .140, -.138), (.12, .122, .096, -.122), (.155, .094, .050, -.106), (.180, .074, .010, -.092), (.198, .048, -.016, -.074), (.208, .022, -.034, -.056)],
    ex=(.056, .143, .038, .0275), J=(.06, -.066), line=[(-.1, -.048), (.05, -.056), (.10, -.068), (.14, -.072), (.18, -.064), (.24, -.060)],
    back=[("hips", (.40, .82)), ("tail1", (.70, .78)), ("tail2", (.92, .80)), ("tail3", (1.09, .92)), ("tail4", (1.10, 1.12))], spine=[("back", (.14, .83)), ("chest", (-.10, .855)), ("neck1", (-.28, .915)), ("neck2", (-.38, .975))],
    hind=[(.110, .42, .74), (.170, .28, .46), (.135, .44, .165), (.140, .38, .0)], fore=[(.130, -.16, .80), (.185, -.10, .46), (.150, -.17, .150), (.155, -.21, .0)],
    hr=[.088, .058, .036, .052], fr=[.070, .050, .036, .052], thigh=(.064, .110, .130), upper=(.058, .076, .120),
    ear=((.150, .020, .010), (.205, -.010, .050), .056, .012, 3.4, .50), snout=(.186, -.012, (.018, .010, .010), (.006, .006, .005), .010, (.60, .38, .30)),
    eye=dict(look=16, up=2, iris=(.42, .23, .09), lid=(.72, .52, .40), pupil=.58), hair=(.042, .036, .018), tail=.040, fine=15., locks=0, least=.05, wide=(.003, .007))


def make(size=2048, fast=1.0, variant="zebra"):
    q_ = CARDS[variant]
    S, ex, big = q_["S"], q_["ex"], q_.get("big", 1.)
    T = Trunk(q_["trunk"])
    H = Head(q_["at"], q_["rows"], pitch=q_["pitch"], sq=q_["sq"])
    B = Dier(variant, S, T, size)
    B.head = H
    B.headin = (-.07, .05)
    tip = q_["rows"][-1][0] - .012
    M = B.mouth = Mouth(H, q_["J"], q_["line"], gape=q_["gape"], lip=.0045)
    B.spine(q_["back"], q_["spine"], H.at)
    B.bone("jaw", "head", M.joint)
    B.sight(*ex[:3])
    paw = q_.get("paw", False)
    hind, fore, hr, fr = q_["hind"], q_["fore"], q_["hr"], q_["fr"]
    B.limb(["thigh", "shin", "foot"] + ([] if paw else ["hoof"]), "hips", hind, hr, reach=.05, tau=.016)
    B.limb(["arm", "fore", "hand"] + ([] if paw else ["nail"]), "chest", fore, fr, reach=.05, tau=.016)
    B.info["soles"] = {"hind": (hind[-1][0], hind[-1][1], 0.), "fore": (fore[-1][0], fore[-1][1], 0.)}
    scales = q_.get("scales", False)

    def colour(P, N, o):
        w = NOISE.fbm(P * F(6.) + 4, 3)
        k = K(B, P, N, ex, tip)
        q_["coat"](o, k, w)
        if not scales:                                                                             # inside its ears it is warm and darker
            mixc(o, (.42, .27, .24), q_.get("oor", .62) * ears(B, P) * ramp(np.asarray(N, F) @ H.f.astype(F), .25, .80))
        mixc(o, NOSE, .92 * (1 - ramp(k.eye, ex[3] * 1.10, ex[3] * 1.36)))
        mixc(o, NOSE, .75 * np.exp(-(M.above(P) / F(.0036)) ** 2) * ramp(k.s, q_["J"][0] + .03, q_["J"][0] + .07))
        o["rgb"] *= (1 + .07 * NOISE.fbm(P * F(26), 2))[:, None]
        o["rough"][:] = .46 if scales else .8

    def rough(P):
        if not scales:
            return F(.0011) * NOISE.fbm(P * F((50, 24, 50)), 2)
        d = CELLS(P * F((13, 9, 13)))[0]
        t, h = place(B, P)
        ridge = ramp(h, .45, .9) * np.maximum(np.cos(P[:, 0] * F(2 * np.pi / .13)), 0) * np.maximum(np.sin(P[:, 1] * F(2 * np.pi / .115)), 0)
        return (F(.0075) * np.minimum(d, F(.35)) / F(.35) + F(.030) * ridge * ramp(P[:, 1], -.75, -.55)).astype(F)
    skin = mouthy(B, Mat((1, 1, 1), .8, detail=colour, bump=rough, grain=.02, wash=.4), inner=(.78, .42, .44), deep=(.32, .10, .13))
    A = asset.Asset("dier_" + variant, B.C, size)
    fld = geo.Field()
    fld.mat = skin
    fld.add(T, *T.box, skin)
    fld.add(M, *M.box(), skin, k=.045)
    if variant in ("leeuwwelp", "aap"):                                                            # a big head on a thin neck: behind the hinge of the jaw it stays whole, else a dark hole shows under the ear
        fld.add(lambda P: smax(H(P), H.local(P)[0] - F(q_["J"][0] - .014), F(.022)), *H.box(.02), skin, k=.010)
    for q in (1, -1):
        if q_.get("brow"):                                                                         # its eyes stand on two hills
            fld.ell(H.world(q * ex[0], ex[1] - .012, ex[2] - .012), (.046, .060, .046), skin, k=.030)
        elif not scales:
            fld.ell(H.world(q * ex[0] * 1.02, ex[1] - .055, ex[2] - .085), (.046 * big, .060, .050), skin, k=.035)
            side = min(max((q_["eye"]["look"] - 20) / 45., 0.), 1.)                                 # eyes that look ahead lie open on the face; those on the side of the head stand on a hill
            fld.ell(H.world(q * ex[0] * (1. - .07 * side), ex[1] - .004 - .012 * (1 - side), ex[2]), (ex[3] * 1.22, ex[3] * (.95 + q_.get("hill", .70) * side), ex[3] * 1.20), skin, k=.024 - .010 * (1 - side))      # a soft hill round the eye; no brow: a ridge above it looks angry from in front
        e = H.world(q * ex[0], ex[1], ex[2])
        fld.add(lambda P, e=e: geo.sphere(P, e, ex[3] * .96), e - .05, e + .05, skin, k=.006, cut=True)
        if q_.get("whisk"):                                                                        # the soft lip under the whiskers
            fld.ell(H.world(q * q_.get("lip", .036), tip - .052, -.040), (q_.get("lip", .036), .038, .030), skin, k=.016)
        if scales:
            fld.ell(H.world(q * .034, .625, .034), (.024, .026, .016), skin, k=.016)
    if "ear" in q_:
        a, b, wide, thick, rnd, pt = q_["ear"]
        ear(B, fld, skin, H.world(*a), H.world(*b), wide, thick, out=(.42, -1., .0), hollow=.60, k=.015, round_=rnd, point=pt)
    if q_["snout"]:
        s0, z0, r0, hole, spread = q_["snout"][:5]
        black = Mat(q_["snout"][5] if len(q_["snout"]) > 5 else NOSE, .28, grain=0., wash=.5, bump=lambda P: F(.0008) * NOISE.fbm(P * F(150), 2))
        snout(fld, B, skin, 0, s0, z0, r0, hole, spread, black if variant != "zebra" and variant != "giraf" else None)
    kind = "paw" if paw else "hoof"
    leg(B, fld, skin, hind, hr, kind=kind, flesh=[((hind[0][0] + .004, hind[0][1] - .02, hind[0][2] - .06), q_["thigh"], -14)])
    leg(B, fld, skin, fore, fr, kind=kind, flesh=[((fore[0][0], fore[0][1], fore[0][2] - .05), q_["upper"], 0)])
    A.sculpt(fld, q_.get("voxel", .0060) / fast, int(11000 * fast), weights=B.weights, keep=.03)
    how = dict(q_["eye"])
    lid = how.pop("lid")
    B.eyes(A, *ex, disc=.94, rim=(.04, .025, .02), lid=Mat(lid, .6, grain=0., wash=.3), gap=64, roll=13, **{**dict(pupil=.66), **how})
    if q_.get("lash"):
        lash(B, A, ex, q_["eye"]["look"], q_["lash"])
    if not paw:
        two, rgb, top = q_["hoof"]
        hooves(B, A, hind, hr[-1] * 1.06, "hoof", split=two, voxel=.0042, rgb=rgb, top=top)
        hooves(B, A, fore, fr[-1] * 1.06, "nail", split=two, voxel=.0042, rgb=rgb, top=top)
    if q_.get("horns") == "giraf":
        hs = geo.Field()
        dark = Mat((.17, .10, .07), .85, grain=.10)
        for q in (1, -1):
            hs.cap(H.world(q * .024, -.020, .050), H.world(q * .034, -.036, .118), .0135, .0110, Mat((.80, .62, .42), .8, grain=.05))
            hs.ell(H.world(q * .0345, -.037, .122), (.0165, .0165, .0150), dark, k=.004)
        B.hard(A, hs, "head", .0036, 360)
    if q_.get("teeth"):                                                                            # small round ones, a smile and nothing else
        ts = geo.Field()
        ivory = Mat((.97, .95, .88), .30, grain=0.)
        for q in (1, -1):
            for i in range(7):
                s = .22 + .056 * i
                x = np.interp(s, [r[0] for r in q_["rows"]], [r[1] for r in q_["rows"]]) * .90
                z = np.interp(s, [p[0] for p in q_["line"]], [p[1] for p in q_["line"]])
                ts.ell(H.world(q * x, s, z - .006), (.0085, .0095, .0170), ivory)
        B.hard(A, ts, "head", .0036, 700)
    if q_.get("whisk"):
        wh = geo.Field()
        for q in (1, -1):
            for i in range(5):
                a = math.radians(-24 + 12 * i)
                c = H.world(q * .050, tip - .045, -.036 - .006 * (i % 2))
                d = H.way(q * math.cos(a) * .92, -.05 + .10 * (i % 2), math.sin(a) * .55 - .05)
                wh.tube([c, c + d * .075, c + d * .150 + (0, 0, -.012)], [.0016, .0013, .0006], Mat((.95, .92, .86), .4, grain=0., wash=0.), k=0.)
        B.hard(A, wh, "head", .0016, 300)
    seat, _ = T.rim(T.place(.05, q_["spine"][0][1][1]), 0)
    B.info["seat"] = [round(float(q) * S, 4) for q in seat]
    B.info["mouth"] = [round(float(q) * S, 4) for q in H.world(0, tip, q_["line"][-2][1])]
    B.info["gape"] = M.gape
    A.light = .22
    if q_["hair"] is None:
        return A, B
    body, neck_, low_ = q_["hair"]
    ztop = hind[0][2] * .74

    def groom(P, N):
        P, N = np.asarray(P, F), np.asarray(N, F)
        s_ = np.sign(P[:, 0])
        s, z = H.local(P)
        eb = ears(B, P)
        head = ramp(s, -.05, .04) * (H(P) < .07) * (1 - eb)
        y1 = T.y.max()
        ty = q_["back"][1][1][0]
        tail = ramp(P[:, 1], ty + .02, ty + .10) * (P[:, 2] > .30 * ztop)
        low = (1 - ramp(P[:, 2], ztop * .62, ztop * .95)) * (1 - tail)
        up = ramp(-P[:, 1], -q_["spine"][2][1][0] - .05, -q_["spine"][2][1][0] + .10) * (1 - head)
        G = np.zeros_like(P)
        G[:] = (0, 1., -.45)
        G[:, 0] = s_ * .14
        G = G * (1 - up)[:, None] + np.array([0, .55, -.85], F) * up[:, None]
        G = G * (1 - low)[:, None] + np.array([0, .2, -1.], F) * low[:, None]
        G = G * (1 - head)[:, None] + (np.stack([s_ * .5, np.zeros(len(P)), np.zeros(len(P))], 1) - H.f[None]).astype(F) * head[:, None]
        G = G * (1 - eb)[:, None] + (H.u[None] * .8 - H.f[None] * .3 + np.stack([s_ * .5, np.zeros(len(P)), np.zeros(len(P))], 1)).astype(F) * eb[:, None]
        L = np.full(len(P), body, F) * (1 - up) + F(neck_) * up
        L = L * (1 - low) + F(low_) * low
        L = L * (1 - tail) + F(q_["tail"] if "tuft" not in q_ else .014) * tail
        L = L * (1 - head) + F(min(.0075, body)) * head
        if "tuft" in q_:
            L = L + F(q_["tuft"]) * ramp(P[:, 1], y1 - .26, y1 - .20)
        elif not q_.get("grip"):                                                                   # the end of a zebra's tail: long; of a rabbit's: a ball
            pass
        if q_.get("mane"):                                                                         # a brush that stands up along its neck
            t, h = place(B, P)
            m = np.exp(-(P[:, 0] / F(.020)) ** 2) * ramp(h, .55, .85) * ramp(-P[:, 1], .24, .36) * (1 - ramp(s, .0, .04)) * (1 - eb)
            L = L * (1 - m) + F(q_["mane"]) * m
            u = N * .9 + np.array([0, .25, .15], F)
            G = G * (1 - m)[:, None] + u * m[:, None]
        if q_.get("lion"):
            m = ramp(-P[:, 1], .28, .44) * ramp(P[:, 2], .64, .78) * (1 - ramp(s, -.010, .035)) * (1 - B.legs(P)) * (1 - eb)
            crown = ramp(z, .030, .100)                                                          # on its brow short and combed back; long where it falls over cheeks and shoulders
            L = L * (1 - m) + F(q_["lion"]) * m * (.75 + .35 * ramp(-P[:, 2], -1.0, -.80)) * (1 - .66 * ramp(s, -.150, .000)) * (1 - .82 * crown * ramp(s, -.220, -.090))
            out = np.stack([s_ * (.75 - .45 * crown), .55 + .75 * crown, -.75 + .80 * crown], 1).astype(F)
            G = G * (1 - m)[:, None] + out * m[:, None]
        G -= N * np.einsum("ij,ij->i", G, N)[:, None]
        G /= np.maximum(np.linalg.norm(G, axis=1, keepdims=True), 1e-6)
        L = L * (1 - eb) + (F(.0045) + F(.006) * ramp(N @ H.f.astype(F), .4, .8)) * eb
        d = np.min([np.linalg.norm(P - np.float32(H.world(q * ex[0], ex[1], ex[2])), axis=1) for q in (1, -1)], 0)
        L = L * ramp(d, ex[3] * 1.12, ex[3] * q_.get("eye_far", 1.8))
        if q_["snout"] and q_.get("nose_fur"):                                                     # hair right up to the button of its nose
            L = L * ramp(np.linalg.norm(P - np.float32(H.world(0, q_["snout"][0], q_["snout"][1])), axis=1), q_["snout"][2][0] * .9, q_["snout"][2][0] * q_.get("nose_far", 1.8))
        else:
            L = L * (1 - ramp(s, tip - .024, tip - .010) * (np.abs(P[:, 0]) < .05))
        L = L * (1 - np.exp(-(M.above(P) / F(.006)) ** 2) * ramp(s, q_["J"][0] + .02, q_["J"][0] + .06) * .97)
        if variant == "aap":                                                                       # its face is bare
            for c in ((.045, .13, .03), (-.045, .13, .03), (0, .16, -.035)):
                L = np.maximum(L * ramp(np.linalg.norm(P - np.float32(H.world(*c)), axis=1), .060, .092), np.minimum(L, F(.0034)))        # down like a peach's, no edge
        L = L * (1 - ramp(-N[:, 2], .6, .85) * (P[:, 2] < .03))
        return G.astype(float), np.maximum(L, 0).astype(float)
    A.groom = groom
    A.how = dict(shell=((4800, 11), (2300, 7), (900, 3)), lock=q_["locks"], lock_kw=dict(wide=q_["wide"], least=q_["least"], long_=q_.get("long_", (1.0, 1.6))), fine=q_["fine"], deep=.72)
    return A, B


def _grow(n, f):
    """A bigger head on the same body."""
    c = CARDS[n]
    c["rows"] = [tuple(f * x for x in r) for r in c["rows"]]
    c["ex"], c["J"], c["line"] = tuple(f * x for x in c["ex"]), tuple(f * x for x in c["J"]), [tuple(f * x for x in p) for p in c["line"]]
    e, s = c["ear"], c["snout"]
    c["ear"] = (tuple(f * x for x in e[0]), tuple(a * f + (b - a) for a, b in zip(e[0], e[1])), *e[2:])
    c["snout"] = (s[0] * f, s[1] * f, *s[2:])


_grow("konijn", 1.24)


def _look(n):
    c = CARDS[n]
    S, at = c["S"], c["at"]
    high, long = at[2] * S, max(1., c["trunk"][0][0] - at[1]) * S
    r = max(high * 1.25, long) * 1.75
    if n == "konijn":                                                                              # its ears stand up as high again
        return [((0, .0, .20), 1.25, 55, 8), ((0, -.10, .27), .62, 28, 4), ((0, .0, .20), 1.25, 145, 14), ((0, .0, .20), 1.25, 88, 3)]
    return [((0, .05 * S, high * .52), r, 55, 8), ((0, (at[1] - .08) * S, at[2] * S), .95 * S * (1.35 if n in ("krokodil", "leeuw", "leeuwin") else 1.), 28, 4), ((0, .05 * S, high * .5), r, 145, 14), ((0, .05 * S, high * .52), r, 88, 3)]


for _n in CARDS:
    globals()["LOOKS_" + _n.upper()] = _look(_n)
LOOKS = _look("zebra")
