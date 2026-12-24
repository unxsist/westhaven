"""Cutting, measuring and joining of sound with numpy alone. One channel, float, 48 kHz inside."""
import wave, struct
from pathlib import Path
import numpy as np

SR = 48000
WS = Path(__file__).resolve().parents[2]              # the project
WAV = WS / "bron" / "fsd" / "wav"
OUT = WS / "Art" / "Sounds"
OLD = Path("/path/to/westhaven/Art/Sounds")
db = lambda x: 20 * np.log10(np.maximum(x, 1e-9))
lin = lambda d: 10 ** (d / 20)


def _fast(n, unit=1):
    """The next length that the fourier transform likes, a multiple of `unit`."""
    best = None
    for f in (1, 3, 5, 9, 15):
        m = f * unit
        while m < n: m *= 2
        best = m if best is None else min(best, m)
    return best


def resample(x, a, b):
    """By the spectrum: exact, without a filter to choose."""
    if a == b or not len(x): return x
    pad = min(len(x), 4096)
    y = np.concatenate([x[:pad][::-1] * np.linspace(0, 1, pad), x, x[-pad:][::-1] * np.linspace(1, 0, pad)])
    if (a, b) == (44100, 48000) or (a, b) == (48000, 44100) or (a, b) == (24000, 48000) or (a, b) == (48000, 24000):
        y = np.concatenate([y, np.zeros(_fast(len(y), {44100: 147, 48000: 160, 24000: 1}[a] if 44100 in (a, b) else 2) - len(y))])
    n = len(y); m = int(round(n * b / a)); X = np.fft.rfft(y); k = min(len(X), m // 2 + 1)
    Y = np.zeros(m // 2 + 1, complex); Y[:k] = X[:k]
    z = np.fft.irfft(Y, m) * m / n; p = int(round(pad * b / a))
    return z[p:p + int(round(len(x) * b / a))]


def read(path, sr=SR):
    with wave.open(str(path)) as w:
        n, c, s, r = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
        raw = w.readframes(n)
    if s == 2: x = np.frombuffer(raw, "<i2").astype(float) / 32768
    elif s == 3: b = np.frombuffer(raw, "u1").reshape(-1, 3).astype(np.int32); x = ((b[:, 0] | b[:, 1] << 8 | b[:, 2] << 16) ^ 0x800000).astype(float) / 0x800000 - 1
    else: raise ValueError(s)
    if c > 1: x = x.reshape(-1, c).mean(1)
    return resample(x, r, sr)


def clip(i): return read(WAV / f"{i}.wav")


def around(x, sr):
    """To another rate for a sound that goes round: exact, also over its join."""
    n = len(x); m = int(round(n * sr / SR)); X = np.fft.rfft(x); Y = np.zeros(m // 2 + 1, complex); k = min(len(X), m // 2 + 1); Y[:k] = X[:k]; return np.fft.irfft(Y, m) * m / n


def write(path, x, sr=SR, extra=b"", circle=False):
    path = Path(path); path.parent.mkdir(parents=True, exist_ok=True)
    y = around(x, sr) if circle and sr != SR else resample(x, SR, sr) if sr != SR else x
    top = np.abs(y).max() if len(y) else 0
    if top > .995: y = y * .995 / top
    rng = np.random.default_rng(1); d = (rng.random(len(y)) - rng.random(len(y))) * (np.abs(y) > 0)      # a breath of noise hides the rounding
    data = np.clip(np.round(y * 32767 + d * .5), -32768, 32767).astype("<i2").tobytes()
    chunks = b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, sr, sr * 2, 2, 16) + extra + b"data" + struct.pack("<I", len(data)) + data
    new = path.with_suffix(".nieuw"); new.write_bytes(b"RIFF" + struct.pack("<I", 4 + len(chunks)) + b"WAVE" + chunks); new.replace(path)      # never in place: the old file can be a hard link into zes


# ---- filters, by the spectrum
def shape(x, gain_of):
    """gain_of(frequencies) -> gain. With quiet at both ends so that nothing comes round."""
    if len(x) < 2: return x
    p = SR // 10; y = np.concatenate([np.zeros(p), x, np.zeros(_fast(len(x) + 2 * p) - len(x) - p)]); X = np.fft.rfft(y); f = np.fft.rfftfreq(len(y), 1 / SR)
    return np.fft.irfft(X * gain_of(f), len(y))[p:p + len(x)]


def low(x, hz, order=2): return shape(x, lambda f: 1 / np.sqrt(1 + (f / hz) ** (2 * order)))
def high(x, hz, order=2): return shape(x, lambda f: 1 / np.sqrt(1 + (hz / np.maximum(f, .1)) ** (2 * order)))
def band(x, a, b, order=2): return high(low(x, b, order), a, order)
def bell(x, hz, gain_db, width=1.): return shape(x, lambda f: lin(gain_db * np.exp(-.5 * (np.log2(np.maximum(f, 1) / hz) / (width / 2)) ** 2)))
def shelf(x, hz, gain_db): return shape(x, lambda f: lin(gain_db / (1 + (hz / np.maximum(f, 1)) ** 2)))


# ---- measures
def level(x, win=.01):
    n = max(1, int(win * SR)); k = len(x) // n
    return np.sqrt((x[:k * n].reshape(k, n) ** 2).mean(1) + 1e-14) if k else np.array([1e-7])


def _k(f):
    s = 1 + (lin(4.) - 1) / (1 + (1500 / np.maximum(f, 1)) ** 2)
    return s / np.sqrt(1 + (38 / np.maximum(f, .1)) ** 4)


def loud(x, win=.4):
    """The loudest moment (LUFS over `win` seconds, about as BS.1770) and the average over what is not silence."""
    y = shape(x, _k); n = int(win * SR)
    if len(y) < n: y = np.concatenate([y, np.zeros(n - len(y))])
    c = np.concatenate([[0], np.cumsum(y ** 2)]); step = max(1, n // 4); m = (c[n::step] - c[:-n:step][:len(c[n::step])]) / n
    m = m[m > 1e-9]
    if not len(m): return -90., -90.
    l = -.691 + 10 * np.log10(m); g = m[l > l.max() - 20]
    return float(l.max()), float(-.691 + 10 * np.log10(g.mean()))


def centre(x):
    S = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / SR)
    return float((S * f).sum() / max(1e-20, S.sum()))


def bands(x):
    """Part of the energy per octave, in dB, from 31 Hz to 16 kHz."""
    S = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2; f = np.fft.rfftfreq(len(x), 1 / SR); t = S.sum() + 1e-20
    return np.array([10 * np.log10(S[(f >= c / 1.414) & (f < c * 1.414)].sum() / t + 1e-9) for c in 31.25 * 2. ** np.arange(10)])


# ---- cutting
def onsets(x, gap=.18, over=8., hz=(150, 9000)):
    """Where something begins: the level rises `over` dB above the quiet just before it."""
    y = band(x, *hz); e = db(level(y, .004)); out = []; last = -1e9
    floor = np.percentile(e, 20)
    for i in range(8, len(e) - 2):
        before = e[max(0, i - 14):i - 1].min()
        if e[i:i + 3].max() - before > over and e[i:i + 3].max() > floor + over and (i * .004 - last) > gap:
            out.append(i * .004); last = i * .004
    return out


def tidy(x, a=.002, b=.03):
    x = x.copy(); n, m = min(len(x) // 2, int(a * SR)), min(len(x) // 2, int(b * SR))
    x[:n] *= .5 - .5 * np.cos(np.linspace(0, np.pi, n)); x[-m:] *= .5 + .5 * np.cos(np.linspace(0, np.pi, m))
    return x


def trim(x, head=-45, tail=-52):
    e = db(level(x, .003)); top = e.max(); on = np.flatnonzero(e > top + head); k = np.flatnonzero(e > top + tail)
    n = int(.003 * SR)
    return x[max(0, on[0] - 1) * n:(k[-1] + 2) * n]


def cut(x, t, seconds, lead=.004, fade=.06): return tidy(x[max(0, int((t - lead) * SR)):int((t + seconds) * SR)], .002, fade)


def even(x, lufs=None, peak=None):
    """To a loudness of the loudest 0.4 s, but never over `peak` dBFS."""
    g = lin(lufs - loud(x)[0]) if lufs is not None else 1e9
    top = np.abs(x).max() + 1e-12
    return x * min(g, lin(-1.5 if peak is None else peak) / top)


def clean(x, quiet, amount=1.6, floor=.08):
    """The steady noise of a recording, learnt from a quiet piece of it, taken away per tone."""
    N, H = 1024, 256; w = np.hanning(N + 1)[:-1]
    def frames(y): k = max(1, (len(y) - N) // H + 1); return np.stack([y[i * H:i * H + N] * w for i in range(k)])
    if len(quiet) < N * 2: return x
    n = np.sqrt((np.abs(np.fft.rfft(frames(quiet), axis=1)) ** 2).mean(0))
    y = np.concatenate([np.zeros(N), x, np.zeros(N * 2)]); F = np.fft.rfft(frames(y), axis=1); m = np.abs(F)
    g = np.maximum(floor, 1 - amount * n / np.maximum(m, 1e-9)); g = np.sqrt(g * (np.concatenate([g[:1], g[:-1]]) + g) / 2)
    z = np.zeros(len(y)); o = np.fft.irfft(F * g, N, axis=1) * w
    for i in range(len(o)): z[i * H:i * H + N] += o[i]
    return z[N:N + len(x)] / 1.5


def loop(x, seconds=None, fade=1., where=None):
    """A piece whose end flows into its beginning. The place is chosen where both ends are most alike."""
    want = int((seconds or (len(x) / SR - fade)) * SR); f = int(fade * SR)
    if want + f > len(x): want = len(x) - f
    e = db(level(x, .05)); best = None
    starts = range(0, len(x) - want - f + 1, max(1, SR // 10)) if where is None else [int(where * SR)]
    for s in starts:
        k0, k1 = s // int(.05 * SR), (s + want + f) // int(.05 * SR); part = e[k0:max(k0 + 2, k1)]
        bad = part.std() + abs(part[:6].mean() - part[-6:].mean()) + .5 * max(0, part.max() - np.median(part) - 8)
        if best is None or bad < best[0]: best = (bad, s)
    s = best[1]; y = x[s:s + want + f].copy(); a, b = y[:f], y[want:want + f]
    c = float(np.clip((a * b).sum() / np.sqrt((a * a).sum() * (b * b).sum() + 1e-12), 0, 1))
    t = np.linspace(0, 1, f); u, v = np.sin(t * np.pi / 2), np.cos(t * np.pi / 2); g = 1 / np.sqrt(1 + 2 * u * v * c)
    z = y[:want].copy(); z[:f] = (a * u + b * v) * g
    return z


def seam(x):
    """How much the join stands out: the step over it against the steps around it (dB), and the level on both sides."""
    y = np.concatenate([x[-2400:], x[:2400]]); d = np.abs(np.diff(y, 2)); return float(db(d[2396:2402].max() / (np.percentile(d, 99) + 1e-9)))


def alike(a, b):
    """1 = the same shape in time and tone. For telling whether variations are really different."""
    n = max(len(a), len(b)); f = lambda x: _map(np.concatenate([x, np.zeros(n - len(x))])); A, B = f(a), f(b)
    return float(np.corrcoef(A.ravel(), B.ravel())[0, 1])


def likeness(sounds):
    """alike() of every pair, each picture made once."""
    n = max(len(s) for s in sounds); return np.corrcoef(np.stack([_map(np.concatenate([s, np.zeros(n - len(s))])).ravel() for s in sounds]))


def _map(x, N=1024, H=512, m=32):
    if len(x) < N: x = np.concatenate([x, np.zeros(N - len(x))])
    k = (len(x) - N) // H + 1; F = np.abs(np.fft.rfft(np.stack([x[i * H:i * H + N] * np.hanning(N) for i in range(k)]), axis=1)) ** 2
    e = np.unique(np.geomspace(2, N // 2, m + 1).astype(int)); return 10 * np.log10(np.stack([F[:, a:b].mean(1) for a, b in zip(e[:-1], e[1:])], 1) + 1e-7)


def picture(items, path, cols=4, w=420, h=190, top=16000, seconds=None):
    """Spectrograms of [(name, sound), ...] on one sheet, low tones below, each with its level drawn over it."""
    from PIL import Image, ImageDraw, ImageFont
    font = ImageFont.truetype("/usr/share/fonts/noto/NotoSans-Regular.ttf", 13); rows = -(-len(items) // cols)
    sheet = Image.new("RGB", (cols * w, rows * h), (18, 20, 26)); draw = ImageDraw.Draw(sheet)
    for i, (name, x) in enumerate(items):
        if seconds: x = np.concatenate([x[:int(seconds * SR)], np.zeros(max(0, int(seconds * SR) - len(x)))])
        N = 2048; W, Hh = w - 10, h - 26; at = np.linspace(0, max(0, len(x) - 1), W).astype(int); y = np.concatenate([np.zeros(N // 2), x, np.zeros(N)])
        F = db(np.abs(np.fft.rfft(np.stack([y[a:a + N] * np.hanning(N) for a in at]), axis=1)) / (N / 4))
        rows_hz = np.geomspace(40, top, Hh)[::-1]; img = F[:, np.clip((rows_hz * N / SR).astype(int), 0, N // 2)].T
        v = np.clip((img + 95) / 80, 0, 1); rgb = np.stack([np.clip(v * 2.2 - .5, 0, 1), np.clip(v * 1.7 - .55, 0, 1) ** 1.2, np.clip(np.sin(v * np.pi) * .8 + v * .1, 0, 1)], 2)
        X, Y = (i % cols) * w + 5, (i // cols) * h + 22
        sheet.paste(Image.fromarray((rgb * 255).astype("u1")), (X, Y))
        l, a = loud(x); draw.text((X, Y - 19), f"{name}  {len(x) / SR:.2f}s  L{l:.0f}  c{centre(x):.0f}", font=font, fill=(235, 235, 235))
    sheet.save(path, quality=88)
