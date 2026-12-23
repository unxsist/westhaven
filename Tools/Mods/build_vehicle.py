"""Blender 4.5+/5.x headless: CodeWalker fragment XML + textures -> game-ready FBX set, textures, manifest, preview.

    blender -b --factory-startup --python build_vehicle.py -- <config.json>

The config is written by convert.py (see README.md). Everything is derived from the XML by hand; no add-ons needed.

Frames
  source (GTA):  +Y nose, +X right, +Z up, metres
  output (game): +X nose, +Y left,  +Z up, metres   -> (x, y, z) = (src.y, -src.x, src.z), a pure rotation
"""
import bpy, sys, os, json, math, re, zlib, struct, time, warnings
warnings.filterwarnings('ignore', category=DeprecationWarning)
import numpy as np
import xml.etree.ElementTree as ET
from mathutils import Vector, Matrix, Quaternion
from mathutils.bvhtree import BVHTree

T0 = time.time()
def log(*a):
    print('[build %6.1fs]' % (time.time() - T0), *a, flush=True)

CFG = json.load(open(sys.argv[sys.argv.index('--') + 1], encoding='utf-8'))
ID = CFG['id']
CLS = CFG.get('class', 'car')
RAW = CFG['raw']
OUT = CFG['out']
os.makedirs(OUT, exist_ok=True)
OPT = CFG.get('options', {})
BUDGET_BODY = OPT.get('body_tris', 150000)
BUDGET_WHEEL = OPT.get('wheel_tris', 15000)
BUDGET_LOW = OPT.get('low_tris', 9000)
BUDGET_PART = OPT.get('part_tris', 12000)
DECAL_LIFT = OPT.get('decal_lift', 0.003)       # metres
DECAL_RANK = {}
NOTES = []                                      # things worth knowing, written to the manifest


# ----------------------------------------------------------------------------------------------- PNG io
def png_read(path):
    """Read an 8-bit RGBA/RGB non-interlaced PNG (what modx writes) into an (h, w, 4) uint8 array."""
    raw = open(path, 'rb').read()
    pos = 8; idat = []; w = h = ctype = None
    while pos < len(raw):
        n, typ = struct.unpack('>I4s', raw[pos:pos + 8])
        body = raw[pos + 8:pos + 8 + n]; pos += 12 + n
        if typ == b'IHDR': w, h, depth, ctype = struct.unpack('>IIBB', body[:10])
        elif typ == b'IDAT': idat.append(body)
    ch = {6: 4, 2: 3}[ctype]
    rows = np.frombuffer(zlib.decompress(b''.join(idat)), dtype=np.uint8).reshape(h, 1 + w * ch)
    if rows[:, 0].any(): raise ValueError('filtered PNG not supported: ' + path)
    px = rows[:, 1:].reshape(h, w, ch)
    if ch == 3: px = np.dstack([px, np.full((h, w, 1), 255, np.uint8)])
    return px

def png_write(path, px):
    h, w, ch = px.shape
    rows = np.empty((h, 1 + w * ch), np.uint8); rows[:, 0] = 0; rows[:, 1:] = px.reshape(h, w * ch)
    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6 if ch == 4 else 2, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(rows.tobytes(), 6)) + chunk(b'IEND', b''))

def image_read(path):
    if path.lower().endswith('.png'):
        try: return png_read(path)
        except Exception as e: log('png_read fallback', os.path.basename(path), e)
    img = bpy.data.images.load(path, check_existing=False)       # DDS (BC7 etc.) through Blender
    w, h = img.size
    if w == 0 or h == 0: raise ValueError('cannot decode ' + path)
    px = np.empty(w * h * 4, np.float32); img.pixels.foreach_get(px)
    bpy.data.images.remove(img)
    return (np.clip(px.reshape(h, w, 4)[::-1], 0, 1) * 255 + 0.5).astype(np.uint8)

def shrink(px, limit):
    h, w = px.shape[:2]
    while max(h, w) > limit and h % 2 == 0 and w % 2 == 0:
        px = (px.reshape(h // 2, 2, w // 2, 2, px.shape[2]).astype(np.uint16).sum(axis=(1, 3)) // 4).astype(np.uint8)
        h, w = px.shape[:2]
    if max(h, w) > limit:                                           # odd sizes: nearest
        f = max(h, w) / limit
        ys = (np.arange(int(h / f)) * f).astype(int); xs = (np.arange(int(w / f)) * f).astype(int)
        px = px[ys][:, xs]
    return px

def hexcol(rgb):
    return '#%02X%02X%02X' % tuple(int(max(0, min(255, round(c)))) for c in rgb[:3])

def unhex(s):
    s = s.lstrip('#'); return [int(s[i:i + 2], 16) / 255 for i in (0, 2, 4)]

def srgb_to_lin(c):
    return [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c]

def safe(name):
    return re.sub(r'[^a-z0-9_]+', '_', name.lower()).strip('_')


# ----------------------------------------------------------------------------------------------- textures
class Tex:
    def __init__(self, name, path):
        self.name, self.path = name, path
        self.px = image_read(path)
        s = self.px[::max(1, self.px.shape[0] // 128), ::max(1, self.px.shape[1] // 128)].astype(np.float32)
        rgb = s[..., :3].reshape(-1, 3); a = s[..., 3].ravel()
        self.h, self.w = self.px.shape[:2]
        self.mean = rgb.mean(0); self.std = float(rgb.std(0).max())
        self.amin = float(a.min()); self.amean = float(a.mean())
        mx = rgb.max(1); mn = rgb.min(1)
        sat = (mx - mn) / np.maximum(mx, 1)
        self.sat_mean = float(((mx - mn) / np.maximum(mx, 1)).mean())
        self.sat_frac = float(((sat > 0.3) & (mx > 60)).mean())      # share of clearly coloured pixels
        self.lum = float((rgb @ np.array([0.2126, 0.7152, 0.0722])).mean() / 255)
        self.flat = self.std < 7 or max(self.w, self.h) <= 16
        self.opaque_frac = float((a > 128).mean())

TEX_DIRS = []
TEX_CACHE = {}
def find_tex(name):
    if not name: return None
    key = safe(name) if False else name.lower()
    if key in TEX_CACHE: return TEX_CACHE[key]
    found = None
    for d in TEX_DIRS:
        for ext in ('.png', '.dds'):
            p = os.path.join(d, re.sub(r'[^a-z0-9_\-+.]', '_', key) + ext)
            if os.path.exists(p):
                try: found = Tex(key, p)
                except Exception as e: log('texture unreadable', p, e)
                break
        if found: break
    TEX_CACHE[key] = found
    return found


# ----------------------------------------------------------------------------------------------- xml
def vec(e, keys='xyz'):
    return [float(e.get(k)) for k in keys]

def read_skeleton(drawable):
    bones = []
    for b in drawable.findall('Skeleton/Bones/Item'):
        t = vec(b.find('Translation')); r = vec(b.find('Rotation'), 'xyzw'); s = vec(b.find('Scale'))
        q = Quaternion((r[3], r[0], r[1], r[2]))
        if q.magnitude < 1e-6: q = Quaternion()
        q.normalize()
        local = Matrix.Translation(t) @ q.to_matrix().to_4x4() @ Matrix.Diagonal((s[0] or 1, s[1] or 1, s[2] or 1, 1))
        bones.append({'name': (b.findtext('Name') or '').lower(), 'tag': int(b.find('Tag').get('value')),
                      'parent': int(b.find('ParentIndex').get('value')), 'local': local})
    for i, b in enumerate(bones):
        b['world'] = bones[b['parent']]['world'] @ b['local'] if 0 <= b['parent'] < i else b['local'].copy()
    if not bones:
        bones.append({'name': 'chassis', 'tag': 0, 'parent': -1, 'local': Matrix(), 'world': Matrix()})
    return bones

def parse_numbers(text, dtype=np.float64):
    try:
        import warnings
        with warnings.catch_warnings():
            warnings.simplefilter('ignore')
            return np.fromstring(text, dtype=dtype, sep=' ')
    except Exception:
        return np.array(text.split(), dtype=dtype)

WIDTH = {'Position': 3, 'BlendWeights': 4, 'BlendIndices': 4, 'Normal': 3, 'Colour0': 4, 'Colour1': 4, 'Tangent': 4, 'Binormal': 3}
def read_geometry(g):
    layout = [c.tag for c in g.find('VertexBuffer/Layout')]
    text = g.findtext('VertexBuffer/Data') or ''
    first = text.strip().split('\n', 1)[0].strip()
    if not first: return None
    widths = [len(p.split()) for p in re.split(r'\s{3,}', first) if p.strip()]
    if len(widths) != len(layout):
        widths = [WIDTH.get(n, 2) for n in layout]
    data = parse_numbers(text).reshape(-1, sum(widths))
    cols = {}; c = 0
    for n, w in zip(layout, widths):
        cols[n] = data[:, c:c + w]; c += w
    idx = parse_numbers(g.findtext('IndexBuffer/Data') or '', np.int64)
    idx = idx[:len(idx) // 3 * 3].reshape(-1, 3).astype(np.int64)
    idx = idx[(idx < len(data)).all(1)]
    ids = g.findtext('BoneIDs')
    bone_ids = [int(x) for x in ids.replace(',', ' ').split()] if ids else None
    return {'cols': cols, 'tris': idx, 'shader': int(g.find('ShaderIndex').get('value')), 'bone_ids': bone_ids}


# ----------------------------------------------------------------------------------------------- load
def pick_xml():
    model = CFG.get('model')
    idx = json.load(open(os.path.join(RAW, 'index.json'), encoding='utf-8'))
    if not model:
        cands = [m for m in idx['models'] if os.path.isdir(os.path.join(RAW, m['name']))]
        model = max(cands, key=lambda m: m['bytes'])['name']
    d = os.path.join(RAW, model)
    for n in (model + '_hi.yft.xml', model + '.yft.xml'):
        if os.path.exists(os.path.join(d, n)):
            return model, os.path.join(d, n)
    raise SystemExit('no fragment xml for ' + model)

MODEL, XML_PATH = pick_xml()
TEX_DIRS.append(os.path.join(RAW, MODEL, 'tex'))
shared = os.path.join(RAW, '_shared')
if os.path.isdir(shared):
    for d in sorted(os.listdir(shared)): TEX_DIRS.append(os.path.join(shared, d))
for extra in OPT.get('tex_dirs', []): TEX_DIRS.append(os.path.join(RAW, extra))
log('model', MODEL, 'xml', XML_PATH, '%.0f MB' % (os.path.getsize(XML_PATH) / 1e6))
ROOT = ET.parse(XML_PATH).getroot()
DRAW = ROOT.find('Drawable')
BONES = read_skeleton(DRAW)
BONE_BY_TAG = {b['tag']: i for i, b in enumerate(BONES)}
BONE_BY_NAME = {b['name']: i for i, b in enumerate(BONES)}
log('bones', len(BONES))

SHADERS = []
for s in DRAW.findall('ShaderGroup/Shaders/Item'):
    sh = {'name': (s.findtext('Name') or s.findtext('FileName') or '').lower().replace('.sps', ''), 'tex': {}, 'vec': {},
          'bucket': int(s.find('RenderBucket').get('value')) if s.find('RenderBucket') is not None else 0}
    for p in s.findall('Parameters/Item'):
        if p.get('type') == 'Texture': sh['tex'][p.get('name').lower()] = (p.findtext('Name') or '').lower() or None
        elif p.get('type') == 'Vector': sh['vec'][p.get('name').lower()] = [float(p.get(k) or 0) for k in 'xyzw']
    SHADERS.append(sh)
log('shaders', len(SHADERS))

# Source -> game frame.
YAW = math.radians(OPT.get('yaw', 0))
FRAME = Matrix.Rotation(YAW, 4, 'Z') @ Matrix(((0, 1, 0, 0), (-1, 0, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1)))
SCALE = float(OPT.get('scale', 1.0))
FRAME3 = np.array(FRAME.to_3x3())
def to_game(p):
    return (np.asarray(p, np.float64) @ FRAME3.T) * SCALE
def bone_pos(i):
    return to_game(np.array(BONES[i]['world'].translation))


# ----------------------------------------------------------------------------------------------- classify bones
EXTRA_NAMES = {'ten': 10, 'eleven': 11, 'twelve': 12}
KEEP_ALL_EXTRAS = OPT.get('extras') == 'all'
KEEP_EXTRAS = set() if KEEP_ALL_EXTRAS else set(OPT.get('extras', []))
DROP_RE = re.compile(r'^(chassis_lowlod|chassis_dummy|mod_col_\d+)$|_l[1-4]$|_ng$|_lod\d?$|'
                     r'^(weapon|missile|bomb|rocket|gun_|turret|gatling|cannon|ammo|torpedo)')
USER_DROP = [re.compile(r) for r in OPT.get('drop_bones', [])]
USER_KEEP = [re.compile(r) for r in OPT.get('keep_bones', [])]
WHEEL_RE = re.compile(r'^wheel(?:mesh)?_([lr])([fr]|m\d)$|^wheel(?:mesh)?_([fr])$')
STATIC_WHEELS = CLS in ('plane', 'heli', 'boat') or OPT.get('static_wheels', False)
BONE_SEEN = {}

def own_part(name):
    """None = drop, 'body', or a special part key."""
    if any(r.search(name) for r in USER_KEEP): return 'body'
    if any(r.search(name) for r in USER_DROP): return None
    m = re.match(r'^extra_?(\d+|ten|eleven|twelve)$', name)
    if m:
        n = EXTRA_NAMES.get(m.group(1)) or int(m.group(1))
        return 'body' if KEEP_ALL_EXTRAS or n in KEEP_EXTRAS else None
    if DROP_RE.search(name): return None
    m = WHEEL_RE.match(name)
    if m:
        key = (m.group(1) + m.group(2)) if m.group(1) else m.group(3)
        return 'wheel:' + key
    if CLS == 'heli':
        if re.match(r'^rotor_main', name): return 'rotor'
        if re.match(r'^rotor_rear', name): return 'tailrotor'
    if CLS == 'plane':
        m = re.match(r'^prop_?(\d+)', name)
        if m: return 'prop:' + m.group(1)
        if re.match(r'^rotor_main', name): return 'prop:1'
    return 'body'

DOOR_RE = re.compile(r'^door_([dp])side_f$')
DOOR_CACHE = {}
def door_of(bi):
    """1 = whatever hangs on the driver's (left) door, 2 = the passenger's, 3 = what turns with the handlebars of a bike."""
    if bi not in DOOR_CACHE:
        i, res, steps = bi, 0, 0
        while 0 <= i < len(BONES) and steps < 64 and not res:
            m = DOOR_RE.match(BONES[i]['name'])
            if m and CLS in ('car', 'truck'): res = 1 if m.group(1) == 'd' else 2
            if CLS == 'bike' and re.match(r'^(handlebars|forks_[ul])$', BONES[i]['name']): res = 3
            if OPT.get('cabin') and re.match(OPT.get('helm_bones', r'^(steeringwheel|handlebars)$'), BONES[i]['name']): res = 4
            i = BONES[i]['parent']; steps += 1
        DOOR_CACHE[bi] = res
    return DOOR_CACHE[bi]

PART_CACHE = {}
def part_of(bi):
    if bi in PART_CACHE: return PART_CACHE[bi]
    chain = []; i = bi
    while 0 <= i < len(BONES) and len(chain) < 64:
        chain.append(i); i = BONES[i]['parent']
    parts = [own_part(BONES[i]['name']) for i in chain]
    if any(p is None for p in parts): res = None
    else: res = next((p for p in parts if p != 'body'), 'body')
    PART_CACHE[bi] = res
    return res


# ----------------------------------------------------------------------------------------------- geometry
CHUNKS = []          # dicts: pos nrm uv uv1 tris shader bone part src
SPACE_NOTES = []

def add_geometry(geo, model_bone, skinned, src, local_matrix=None):
    c = geo['cols']
    pos = c['Position'][:, :3].astype(np.float64)
    nrm = c['Normal'][:, :3].astype(np.float64) if 'Normal' in c else None
    uv = c['TexCoord0'][:, :2].astype(np.float64) if 'TexCoord0' in c else np.zeros((len(pos), 2))
    uv1 = c['TexCoord1'][:, :2].astype(np.float64) if 'TexCoord1' in c else None
    tris = geo['tris']
    if len(tris) == 0: return
    if skinned and 'BlendIndices' in c and 'BlendWeights' in c:
        best = np.argmax(c['BlendWeights'], axis=1)
        bi = c['BlendIndices'].astype(np.int64)[np.arange(len(pos)), best]
        if geo['bone_ids']:
            lut = np.array(geo['bone_ids'] + [0] * 256, np.int64)
            bi = lut[np.clip(bi, 0, len(lut) - 1)]
        bi = np.clip(bi, 0, len(BONES) - 1)
    else:
        bi = np.full(len(pos), min(max(model_bone, 0), len(BONES) - 1), np.int64)
    if local_matrix is not None:
        m = np.array(local_matrix)
        pos = pos @ m[:3, :3].T + m[:3, 3]
        if nrm is not None: nrm = nrm @ m[:3, :3].T
    tb = bi[tris[:, 0]]
    for b in np.unique(tb):
        t = tris[tb == b]
        used, inv = np.unique(t, return_inverse=True)
        CHUNKS.append({'pos': pos[used], 'nrm': nrm[used] if nrm is not None else None, 'uv': uv[used],
                       'uv1': uv1[used] if uv1 is not None else None, 'tris': inv.reshape(-1, 3),
                       'shader': geo['shader'], 'bone': int(b), 'src': src})

def read_models(drawable, src, child_bone=None):
    n = 0
    for m in drawable.findall('DrawableModelsHigh/Item'):
        skinned = m.find('HasSkin').get('value') == '1'
        mb = int(m.find('BoneIndex').get('value'))
        geos = [read_geometry(g) for g in m.findall('Geometries/Item')]
        geos = [g for g in geos if g is not None]
        local = None
        if child_bone is not None:
            mb = child_bone; skinned = False
            local = BONES[child_bone]['world']             # fragment child drawables are stored bone-local
        elif not skinned and mb > 0:
            # Decide empirically whether this unskinned model is stored in model space or bone-local space:
            # a bone-local part sits around the origin, a model-space part sits around its bone.
            pts = np.vstack([g['cols']['Position'][:, :3] for g in geos]) if geos else np.zeros((1, 3))
            centre = (pts.min(0) + pts.max(0)) / 2
            bp = np.array(BONES[mb]['world'].translation)
            if np.linalg.norm(bp) > 0.25:
                is_local = np.linalg.norm(centre) < np.linalg.norm(centre - bp)
                SPACE_NOTES.append((BONES[mb]['name'], 'bone-local' if is_local else 'model-space',
                                    [round(float(x), 2) for x in centre], [round(float(x), 2) for x in bp]))
                if is_local: local = BONES[mb]['world']
        for g in geos:
            add_geometry(g, mb, skinned, src, local); n += 1
    return n

n_main = read_models(DRAW, 'main')
LOD = ROOT.find('Physics/LOD1')
n_child = 0
if LOD is not None:
    groups = [(g.findtext('Name') or '').lower() for g in LOD.findall('Groups/Item')]
    for ci, c in enumerate(LOD.findall('Children/Item')):
        d = c.find('Drawable')
        if d is None or d.find('DrawableModelsHigh') is None: continue
        tag = int(c.find('BoneTag').get('value'))
        bi = BONE_BY_TAG.get(tag)
        if bi is None:
            gi = int(c.find('GroupIndex').get('value'))
            bi = BONE_BY_NAME.get(groups[gi] if gi < len(groups) else '', 0)
        n_child += read_models(d, 'child:' + BONES[bi]['name'], child_bone=bi)
log('geometries main', n_main, 'child', n_child, 'chunks', len(CHUNKS), 'tris', sum(len(c['tris']) for c in CHUNKS))
for note in SPACE_NOTES[:40]: log('space', *note)

# Something that was modelled folded or shut, such as the wingtips of a carrier plane: options.turn_bones =
# {"bone": ["x|y|z", degrees]} turns that bone and everything on it about its own place, in the axes of the source.
for name, (axis, degrees) in OPT.get('turn_bones', {}).items():
    root = BONE_BY_NAME.get(name.lower())
    if root is None: raise SystemExit('turn_bones: no bone ' + name)
    here = BONES[root]['world'].translation.copy()
    turn = Matrix.Translation(here) @ Matrix.Rotation(math.radians(degrees), 4, axis.upper()) @ Matrix.Translation(-here)
    family = {root}
    for i, b in enumerate(BONES):
        if b['parent'] in family: family.add(i)
    m = np.array(turn); moved = 0
    for c in CHUNKS:
        if c['bone'] not in family: continue
        c['pos'] = c['pos'] @ m[:3, :3].T + m[:3, 3]
        if c['nrm'] is not None: c['nrm'] = c['nrm'] @ m[:3, :3].T
        moved += len(c['tris'])
    for i in family: BONES[i]['world'] = turn @ BONES[i]['world']
    log('turned', name, axis, degrees, 'bones', len(family), 'tris', moved)

# Into the game frame. The game culls by triangle winding, so the winding is kept as it is (stored normals can be
# wrong without anyone noticing in game). options.orient = "normals" turns triangles to their normals instead.
flipped = dupes = 0
for c in CHUNKS:
    c['pos'] = to_game(c['pos'])
    if c['nrm'] is not None:
        n = c['nrm'] @ FRAME3.T
        ln = np.linalg.norm(n, axis=1, keepdims=True)
        c['nrm'] = np.where(ln > 1e-6, n / np.maximum(ln, 1e-9), np.array([0, 0, 1.0]))
    p = c['pos']; t = c['tris']
    t = t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]
    if OPT.get('orient') == 'normals' and c['nrm'] is not None and len(t):
        fn = np.cross(p[t[:, 1]] - p[t[:, 0]], p[t[:, 2]] - p[t[:, 0]])
        vn = c['nrm'][t[:, 0]] + c['nrm'][t[:, 1]] + c['nrm'][t[:, 2]]
        back = (fn * vn).sum(1) < 0
        if back.any():
            t = t.copy(); t[back] = t[back][:, [0, 2, 1]]; flipped += int(back.sum())
    if len(t):                                                       # exact repeats only (same winding)
        canon = np.take_along_axis(t, (np.argmin(t, axis=1)[:, None] + np.arange(3)) % 3, axis=1)
        _, first = np.unique(canon, axis=0, return_index=True)
        if len(first) < len(t):
            dupes += len(t) - len(first); t = t[np.sort(first)]
    c['tris'] = t
    c['part'] = part_of(c['bone'])
    name = BONES[c['bone']]['name']
    BONE_SEEN[name] = BONE_SEEN.get(name, 0) + len(t)
CHUNKS = [c for c in CHUNKS if len(c['tris'])]
if OPT.get('list_chunks'):                                           # diagnostics: every chunk with its extent
    for c in CHUNKS:
        used = np.unique(c['tris'])
        lo = c['pos'][used].min(0); hi = c['pos'][used].max(0)
        log('chunk src=%s shader=%d bone=%s part=%s tris=%d min=%s max=%s' % (c.get('src'), c['shader'], BONES[c['bone']]['name'], c['part'], len(c['tris']), np.round(lo, 2), np.round(hi, 2)))
log('repeated triangles removed:', dupes, ' turned to match normals:', flipped)
log('bones with geometry:', ', '.join('%s=%d%s' % (k, v, '' if part_of(BONE_BY_NAME[k]) else '(drop)') for k, v in sorted(BONE_SEEN.items())))


# ----------------------------------------------------------------------------------------------- materials
PAINT = unhex(CFG.get('default_paint', '#C8C8C8'))
PAINT2 = unhex(CFG.get('default_paint2', '#202020'))
SLOTS = {}        # slot name -> dict(kind, texture(Tex or None), normal(Tex), color, uvset, alpha)
TEX_OUT = {}      # output file -> (px, keep_alpha, limit)
HINT_CHROME = re.compile(r'chrome|alloy|silver|alumin|steel|metal(?!lic_black)|mirror')
HINT_RUBBER = re.compile(r'tyre|tire(?!d)|rubber')
GLASS_TEX = re.compile(r'^vehicle_generic_glass(?!dirt)|glasswindows')
DROP_SHADER = re.compile(r'blurredrotor|^(ped|weapon)|vehicle_track_ammo')
USER_DROP_SHADER = [re.compile(r) for r in OPT.get('drop_shaders', [])]
FORCE = {k.lower(): v for k, v in OPT.get('slots', {}).items()}     # texture or shader name -> slot name

WEAPON_TEX = re.compile(r'(?:^|[_\W])(aim[-_]?\d+|agm[-_]?\d+|gbu[-_]?\d+|mk[-_]?8\d|amraam|sidewinder|paveway|hellfire|jdam|missile|bomb(?!ardier)|rocket|minigun|gatling|cannon(?!dale))', re.I)

def flat_role(tex, name_hint, in_wheel):
    """Role slot for an untextured / flat-coloured surface."""
    hint = (name_hint or '')
    if tex is not None and tex.flat:
        r, g, b = tex.mean; mx, mn = max(r, g, b), min(r, g, b)
        sat = (mx - mn) / max(mx, 1)
        if sat > 0.35 and mx > 70: return None                      # a real colour: keep as tiny texture
        if in_wheel: return 'Rubber' if tex.lum < 0.12 or HINT_RUBBER.search(hint) else 'Rim'
        if HINT_CHROME.search(hint): return 'Chrome'
        if hint.startswith('vehicle_generic'): return 'Chrome' if tex.lum > 0.5 else 'Trim'
        return 'Trim' if tex.lum < 0.22 else None                    # a mod's own light grey / white: keep its colour
    if in_wheel: return 'Rubber' if HINT_RUBBER.search(hint) else 'Rim'
    if HINT_RUBBER.search(hint): return 'Rubber'
    if HINT_CHROME.search(hint): return 'Chrome'
    return 'Trim'

def register(slot, kind, tex=None, normal=None, color=None, uvset=0, **kw):
    slot = slot[:56].rstrip('_')                                     # material names over 63 bytes get cut differently by every tool
    if slot not in SLOTS:
        SLOTS[slot] = dict(kind=kind, tex=tex, normal=normal, color=color, uvset=uvset, **kw)
    elif normal is not None and SLOTS[slot].get('normal') is None:
        SLOTS[slot]['normal'] = normal
    return slot

def slot_for(si, in_wheel, radial=None):
    """Shader index -> (slot name, uv set) or None to drop the surface."""
    sh = SHADERS[si] if 0 <= si < len(SHADERS) else {'name': 'default', 'tex': {}, 'vec': {}, 'bucket': 0}
    name = sh['name']
    if DROP_SHADER.search(name) or any(r.search(name) for r in USER_DROP_SHADER): return None
    dname = sh['tex'].get('diffusesampler') or sh['tex'].get('diffusesampler2') and None
    if any(r.search(dname or '') for r in USER_DROP_SHADER): return None
    if dname and WEAPON_TEX.search(dname) and not OPT.get('keep_weapons'): return None   # no ordnance in this game
    tex = find_tex(dname)
    bump = find_tex(sh['tex'].get('bumpsampler'))
    if bump is not None and (bump.flat or 'blank' in bump.name): bump = None
    md = sh['vec'].get('matdiffusecolor', [1, 1, 1, 1])
    paint = int(round(md[1])) if abs(md[0] - 2) < 1e-3 and abs(md[1] - md[2]) < 1e-3 else 0
    forced = FORCE.get(dname or '') or FORCE.get(name)
    if forced:
        kind = {'Paint': 'paint', 'Paint2': 'paint2', 'Glass': 'glass', 'Chrome': 'chrome', 'Rubber': 'rubber', 'Rim': 'rim', 'Trim': 'trim'}.get(forced)
        if kind: return register(forced, kind), 0
        if forced == 'Drop': return None
    is_glass = 'vehglass' in name or name in ('glass', 'glass_spec', 'glass_pv', 'glass_emissive')
    if is_glass and tex is not None and tex.amin >= 250 and not (dname or '').startswith('vehicle_generic'):
        is_glass = False                                             # a glass shader on a fully opaque texture: a glossy solid panel
    if GLASS_TEX.search(dname or '') and 'emissive' not in name and (tex is None or tex.amean < 200):
        is_glass = True                                              # the game's window texture on a decal shader: lenses, windscreens
    if is_glass:
        if tex is not None:
            r, g, b = tex.mean; mx, mn = max(r, g, b), min(r, g, b)
            if (mx - mn) / max(mx, 1) > 0.45 and mx > 90:
                return register('Glass_' + safe(tex.name), 'glass', color=hexcol(tex.mean), opacity=round(tex.amean / 255, 2)), 0
        return register('Glass', 'glass'), 0
    if 'licenseplate' in name:
        bg = find_tex(sh['tex'].get('platebgsampler'))
        if bg is not None and not bg.flat:
            return texture_slot(bg, None, False), 0
        return register('Tex_plate', 'textured', color='#F6C800', generated='plate'), 0
    if 'lightsemissive' in name or name in ('emissive', 'emissivestrong', 'emissivenight', 'vehicle_emissive_opaque', 'vehicle_emissive_alpha', 'vehicle_tire_emissive', 'vehicle_track_emissive'):
        if tex is not None and tex.amean < 12: return None          # fully transparent: a night-only glow overlay
        if tex is None or (tex.flat and tex.sat_mean < 0.25):
            return register('Light_plain', 'emissive', color=hexcol(tex.mean) if tex is not None else '#FFFFFF'), 0
        return register('Light_' + safe(tex.name), 'emissive', tex=tex, color=hexcol(tex.mean)), 0
    # paint with a livery on the second UV set (police / ambulance / race liveries)
    d2 = find_tex(sh['tex'].get('diffusesampler2')) if name.startswith('vehicle_paint') else None
    if d2 is not None and not d2.flat and d2.amean > 12 and not OPT.get('no_livery') and (paint in (1, 2) or tex is None or tex.flat):
        # untinted variant: the shader's own diffuse colour is the base under the livery
        base = PAINT if paint == 1 else PAINT2 if paint == 2 else tuple(min(1.0, max(0.0, float(c))) for c in md[:3])
        return register('Tex_' + safe(d2.name), 'textured', tex=d2, color=hexcol(d2.mean), uvset=1, over=base, livery=True), 1
    if paint in (1, 2):
        livery = tex is not None and not tex.flat and max(tex.w, tex.h) >= 256 and (tex.sat_frac > 0.04 or tex.lum < 0.45) and not OPT.get('no_livery')
        if livery:
            return texture_slot(tex, bump, False, livery=True), 0
        return register('Paint' if paint == 1 else 'Paint2', 'paint' if paint == 1 else 'paint2'), 0
    if paint == 4 and (tex is None or tex.flat):
        return register('Rim', 'rim'), 0
    if in_wheel or name.startswith('vehicle_tire') and tex is None:
        if tex is None or tex.flat:
            role = flat_role(tex, dname, True)
            if role == 'Rim' and radial is not None and radial > 0.93 and (tex is None or tex.lum < 0.3): role = 'Rubber'
            if role: return register(role, role.lower()), 0
    if tex is None or tex.flat:
        role = flat_role(tex, dname or name, in_wheel)
        if role: return register(role, role.lower()), 0
    masked = (re.search(r'badges|decal|cutout|vehicle_detail$', name) is not None) and tex.amin < 200 and tex.opaque_frac < 0.985
    return texture_slot(tex, bump, masked), 0

def texture_slot(tex, bump, masked, **kw):
    slot = ('TexA_' if masked else 'Tex_') + safe(tex.name)
    return register(slot, 'masked' if masked else 'textured', tex=tex, normal=bump, color=hexcol(tex.mean), **kw)


# ----------------------------------------------------------------------------------------------- parts
def wheel_hubs():
    hubs = {}
    for i, b in enumerate(BONES):
        m = re.match(r'^wheel_([lr])([fr]|m\d)$|^wheel_([fr])$', b['name'])
        if m and part_of(i) is not None:
            hubs[(m.group(1) + m.group(2)) if m.group(1) else m.group(3)] = bone_pos(i)
    return hubs
HUBS = wheel_hubs()
def hub_order(k):
    side = 0 if k[0] == 'l' else 1
    axle = {'f': 0, 'r': 1}.get(k[1:], None) if len(k) > 1 else {'f': 0, 'r': 1}[k]
    if axle is None: axle = 1 + int(k[2:])
    return (axle, side)
HUB_KEYS = sorted(HUBS, key=hub_order)
log('wheel hubs', {k: [round(float(x), 3) for x in HUBS[k]] for k in HUB_KEYS})

PARTS = {}
for c in CHUNKS:
    if c['part'] is None: continue
    PARTS.setdefault(c['part'], []).append(c)

def stats(chunks):
    pts = np.vstack([c['pos'] for c in chunks])
    return pts.min(0), pts.max(0), sum(len(c['tris']) for c in chunks)

# Wheel meshes: make each hub-local.
WHEEL_MESH = {}       # key -> chunks (hub-local, built as that wheel)
for part, chunks in list(PARTS.items()):
    if not part.startswith('wheel:'): continue
    key = part.split(':')[1]
    hub = HUBS.get(key)
    if hub is None:
        log('wheel geometry without hub bone', key); PARTS.setdefault('body', []).extend(chunks); del PARTS[part]; continue
    local = []
    for c in chunks:
        c = dict(c); c['pos'] = c['pos'] - hub; local.append(c)
    WHEEL_MESH[key] = local
    del PARTS[part]

def wheel_dims(chunks):
    pts = np.vstack([c['pos'] for c in chunks])
    radius = float(np.percentile(np.hypot(pts[:, 0], pts[:, 2]), 99.9))
    return radius, float(pts[:, 1].max() - pts[:, 1].min())

def mirrored(chunks):
    """Left <-> right wheel: rotate half a turn about the vertical axis."""
    out = []
    for c in chunks:
        c = dict(c); c['pos'] = c['pos'] * np.array([-1, -1, 1.0])
        if c['nrm'] is not None: c['nrm'] = c['nrm'] * np.array([-1, -1, 1.0])
        out.append(c)
    return out

def as_left(key):
    ch = WHEEL_MESH[key]
    return ch if key[0] != 'r' or len(key) == 1 else mirrored(ch)

WHEELS = {}           # 'front' / 'rear' -> dict(chunks, radius, width)
if WHEEL_MESH and not STATIC_WHEELS:
    fk = next((k for k in ('lf', 'rf', 'f', 'lr', 'rr') if k in WHEEL_MESH), sorted(WHEEL_MESH)[0])
    r, w = wheel_dims(WHEEL_MESH[fk])
    WHEELS['front'] = {'chunks': as_left(fk), 'radius': r, 'width': w, 'key': fk}
    rk = next((k for k in ('lr', 'rr', 'lm1', 'rm1') if k in WHEEL_MESH and k != fk), None)
    if rk:
        r2, w2 = wheel_dims(WHEEL_MESH[rk])
        t1 = sum(len(c['tris']) for c in WHEEL_MESH[fk]); t2 = sum(len(c['tris']) for c in WHEEL_MESH[rk])
        if abs(r2 - r) > 0.03 * r or abs(w2 - w) > 0.10 * w or abs(t2 - t1) > 0.25 * t1:
            WHEELS['rear'] = {'chunks': as_left(rk), 'radius': r2, 'width': w2, 'key': rk}
    log('wheels', {k: (round(v['radius'], 3), round(v['width'], 3), v['key']) for k, v in WHEELS.items()})
elif WHEEL_MESH and STATIC_WHEELS:
    # Aircraft / boats on trailers: bake every wheel into the body at its hub.
    for key in HUB_KEYS:
        src = key if key in WHEEL_MESH else next((k for k in WHEEL_MESH if k[0] == key[0]), sorted(WHEEL_MESH)[0])
        ch = WHEEL_MESH[src]
        if src != key and len(src) > 1 and len(key) > 1 and src[0] != key[0]: ch = mirrored(ch)
        for c in ch:
            c = dict(c); c['pos'] = c['pos'] + HUBS[key]; PARTS.setdefault('body', []).append(c)

def hub_wheel(key):
    """Which exported wheel mesh a hub uses."""
    if 'rear' in WHEELS and not (key in ('lf', 'rf', 'f')): return 'rear'
    return 'front'

# Rotors / props: hub-local.
SPINNERS = {}         # name -> dict(chunks, hub, axis)
def spinner(part, name, bone_names, axis):
    chunks = PARTS.pop(part, None)
    if not chunks: return
    bi = next((BONE_BY_NAME[n] for n in bone_names if n in BONE_BY_NAME), chunks[0]['bone'])
    hub = bone_pos(bi)
    pts = np.vstack([c['pos'] for c in chunks])
    if np.linalg.norm(hub) < 1e-4 or np.linalg.norm((pts.min(0) + pts.max(0)) / 2 - hub) > 0.6 * np.linalg.norm(pts.max(0) - pts.min(0)) + 0.5:
        hub = (pts.min(0) + pts.max(0)) / 2          # bone is not at the hub: use the mesh centre
    local = []
    for c in chunks:
        c = dict(c); c['pos'] = c['pos'] - hub; local.append(c)
    SPINNERS[name] = {'chunks': local, 'hub': hub, 'axis': axis}

if CLS == 'heli':
    spinner('rotor', 'Rotor', ['rotor_main'], 'z')
    spinner('tailrotor', 'TailRotor', ['rotor_rear'], 'y')
PROP_HUBS = []
if CLS == 'plane':
    keys = sorted([p for p in PARTS if p.startswith('prop:')], key=lambda p: int(p.split(':')[1]))
    for i, p in enumerate(keys):
        n = p.split(':')[1]
        if i == 0:
            spinner(p, 'Prop', ['prop_' + n, 'prop' + n, 'rotor_main'], 'x')
            if 'Prop' in SPINNERS: PROP_HUBS.append(SPINNERS['Prop']['hub'])
        else:
            chunks = PARTS.pop(p)
            bi = next((BONE_BY_NAME[x] for x in ('prop_' + n, 'prop' + n) if x in BONE_BY_NAME), chunks[0]['bone'])
            PROP_HUBS.append(bone_pos(bi))

BODY = PARTS.pop('body', [])
for part, chunks in PARTS.items():
    log('unassigned part folded into body:', part); BODY.extend(chunks)
if not BODY: raise SystemExit('no body geometry')


# ----------------------------------------------------------------------------------------------- origin
bmin, bmax, btris = stats(BODY)
log('body bbox', np.round(bmin, 3), np.round(bmax, 3), 'tris', btris)
origin = np.array([(bmin[0] + bmax[0]) / 2, (bmin[1] + bmax[1]) / 2, bmin[2]])
if CLS in ('car', 'truck', 'bike') and HUBS and WHEELS:
    xs = [HUBS[k][0] for k in HUB_KEYS]
    ground = float(np.mean([HUBS[k][2] - WHEELS[hub_wheel(k)]['radius'] for k in HUB_KEYS]))
    origin = np.array([(max(xs) + min(xs)) / 2, float(np.mean([HUBS[k][1] for k in HUB_KEYS])), ground])
elif CLS in ('plane', 'heli'):
    origin[1] = 0.0 if abs(bmin[1] + bmax[1]) < 0.4 else origin[1]
    if len(HUBS) >= 2:
        wide = max(abs(HUBS[k][1]) for k in HUBS)
        main = [HUBS[k] for k in HUBS if abs(HUBS[k][1]) > 0.5 * wide] if wide > 0.3 else list(HUBS.values())
        origin[0] = float(np.mean([h[0] for h in main]))
    else:
        pts = np.vstack([c['pos'] for c in BODY])
        low = pts[pts[:, 2] < bmin[2] + 0.06]
        origin[0] = float((low[:, 0].min() + low[:, 0].max()) / 2)
elif CLS == 'boat':
    wl = OPT.get('waterline')
    origin[2] = float(wl) * SCALE if wl is not None else bmin[2] + OPT.get('draft', 0.22) * (bmax[2] - bmin[2])
if 'ground' in OPT: origin[2] = float(OPT['ground']) * SCALE
if 'origin_x' in OPT: origin[0] = float(OPT['origin_x']) * SCALE
log('origin (game frame, before shift)', np.round(origin, 3))
for c in BODY: c['pos'] = c['pos'] - origin
for k in HUBS: HUBS[k] = HUBS[k] - origin
for s in SPINNERS.values(): s['hub'] = s['hub'] - origin
PROP_HUBS = [h - origin for h in PROP_HUBS]
bmin, bmax = bmin - origin, bmax - origin


# ----------------------------------------------------------------------------------------------- blender meshes
bpy.ops.wm.read_factory_settings(use_empty=True)
SCENE = bpy.context.scene
MATS = {}
def material(slot):
    if slot not in MATS: MATS[slot] = bpy.data.materials.new(slot)
    return MATS[slot]

def build_object(name, chunks, in_wheel=False, glass=None):
    """glass: None = everything, True = only glass slots, False = everything but glass."""
    radius = None
    if in_wheel:
        allp = np.vstack([c['pos'] for c in chunks]); radius = float(np.hypot(allp[:, 0], allp[:, 2]).max()) or 1.0
    P, N, UV, T, M, D = [], [], [], [], [], []
    slots = []; base = 0
    for c in chunks:
        radial = float(np.percentile(np.hypot(c['pos'][:, 0], c['pos'][:, 2]), 90)) / radius if in_wheel else None
        res = slot_for(c['shader'], in_wheel, radial)
        if res is None: continue
        slot, uvset = res
        is_glass = SLOTS[slot]['kind'] == 'glass'
        if glass is not None and is_glass != glass: continue
        if slot not in slots: slots.append(slot)
        uv = c['uv1'] if uvset == 1 and c['uv1'] is not None else c['uv']
        nrm = c['nrm'] if c['nrm'] is not None else np.tile([0, 0, 1.0], (len(c['pos']), 1))
        pos = c['pos']
        if SLOTS[slot]['kind'] == 'masked':                         # GTA depth-biases decals; lift them off the panel instead
            pos = pos + nrm * (DECAL_LIFT + 0.0005 * min(DECAL_RANK.setdefault(c['shader'], len(DECAL_RANK)), 10))
        P.append(pos); UV.append(uv); T.append(c['tris'] + base); M.append(np.full(len(c['tris']), slots.index(slot)))
        D.append(np.full(len(c['tris']), door_of(c['bone']) if not in_wheel else 0))
        N.append(nrm)
        base += len(c['pos'])
    if not P: return None
    P = np.vstack(P); N = np.vstack(N); UV = np.vstack(UV); T = np.vstack(T); M = np.concatenate(M); D = np.concatenate(D)
    UV = np.column_stack([UV[:, 0], 1.0 - UV[:, 1]])                  # DirectX V down -> V up
    me = bpy.data.meshes.new(name)
    me.vertices.add(len(P)); me.vertices.foreach_set('co', P.astype(np.float32).ravel())
    me.loops.add(len(T) * 3); me.loops.foreach_set('vertex_index', T.astype(np.int32).ravel())
    me.polygons.add(len(T))
    me.polygons.foreach_set('loop_start', np.arange(0, len(T) * 3, 3, dtype=np.int32))
    me.polygons.foreach_set('loop_total', np.full(len(T), 3, np.int32))
    me.polygons.foreach_set('material_index', M.astype(np.int32))
    me.polygons.foreach_set('use_smooth', np.ones(len(T), bool))
    layer = me.uv_layers.new(name='UVMap')
    luv = UV[T.ravel()].astype(np.float32).ravel()
    try: layer.uv.foreach_set('vector', luv)
    except Exception: layer.data.foreach_set('uv', luv)
    for s in slots: me.materials.append(material(s))
    me.attributes.new('door', 'INT', 'FACE').data.foreach_set('value', D.astype(np.int32))
    me.update(calc_edges=True)
    nv = len(me.vertices)
    me.validate(verbose=False)
    me.update()
    try:
        if len(me.vertices) == nv: me.normals_split_custom_set_from_vertices(N.astype(np.float32).tolist())
    except Exception as e:
        log('custom normals failed', name, e)
    ob = bpy.data.objects.new(name, me)
    SCENE.collection.objects.link(ob)
    return ob

def tri_count(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)

def activate(ob):
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True); bpy.context.view_layer.objects.active = ob

def duplicate(ob, name):
    cp = ob.copy(); cp.data = ob.data.copy(); cp.name = name; cp.data.name = name
    SCENE.collection.objects.link(cp)
    return cp

def transfer_normals(ob, src):
    try:
        activate(ob)
        mod = ob.modifiers.new('n', 'DATA_TRANSFER')
        mod.object = src; mod.use_loop_data = True; mod.data_types_loops = {'CUSTOM_NORMAL'}; mod.loop_mapping = 'POLYINTERP_NEAREST'
        bpy.ops.object.modifier_apply(modifier=mod.name)
    except Exception as e:
        log('normal transfer failed', ob.name, e)

def weld(ob, dist=0.0002):
    import bmesh
    bm = bmesh.new(); bm.from_mesh(ob.data)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=dist)
    bm.to_mesh(ob.data); bm.free(); ob.data.update()

def split_fins(ob):
    """After a wide weld: drop collapsed and repeated faces, then cut the mesh open along every edge that three or more
    faces share, so that edge collapse (which refuses to touch such edges) can work on each sheet."""
    import bmesh
    bm = bmesh.new(); bm.from_mesh(ob.data)
    bmesh.ops.dissolve_degenerate(bm, dist=1e-5, edges=bm.edges)
    seen = set(); dead = []
    for f in bm.faces:
        v = [x.index for x in f.verts]; i = v.index(min(v)); key = tuple(v[i:] + v[:i])
        if key in seen: dead.append(f)
        else: seen.add(key)
    if dead: bmesh.ops.delete(bm, geom=dead, context='FACES')
    fins = [e for e in bm.edges if len(e.link_faces) > 2]
    if fins: bmesh.ops.split_edges(bm, edges=fins)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
    bm.to_mesh(ob.data); bm.free(); ob.data.update()
    return len(fins)

def snap_strays(ob, ref, limit=0.03):
    """Edge collapse can shoot a vertex far away on thin rods (antennas, wires). Put any vertex that ended up
    more than `limit` from every original vertex back onto the nearest original one."""
    from mathutils import kdtree
    rco, _ = mesh_arrays(ref)
    if not len(rco): return 0
    tree = kdtree.KDTree(len(rco))
    for i, v in enumerate(rco): tree.insert(v, i)
    tree.balance()
    me = ob.data; n = len(me.vertices)
    co = np.empty(n * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    moved = 0
    for i in range(n):
        near, _, dist = tree.find(co[i])
        if dist > limit: co[i] = near; moved += 1
    if moved:
        me.vertices.foreach_set('co', co.ravel()); me.update()
        log('stray vertices after reduction put back:', moved, 'in', ob.name)
    return moved

def decimate(ob, target, keep_normals=True, weights=None):
    n = tri_count(ob)
    if n <= target: return n
    src = duplicate(ob, ob.name + '_src')
    weld(ob)
    activate(ob)
    mod = ob.modifiers.new('d', 'DECIMATE')
    mod.ratio = max(0.01, target / max(1, tri_count(ob))); mod.use_collapse_triangulate = True
    if weights is not None:
        vg = ob.vertex_groups.new(name='keep')
        for value, idxs in weights: vg.add(idxs, value, 'REPLACE')
        mod.vertex_group = 'keep'; mod.invert_vertex_group = True; mod.vertex_group_factor = OPT.get('protect', 4.0)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    snap_strays(ob, src)
    if keep_normals: transfer_normals(ob, src)
    bpy.data.objects.remove(src, do_unlink=True)
    return tri_count(ob)

def decimate_protected(ob, target, keep_positions, normals=True):
    """Collapse-decimate, strongly preferring vertices that are not in keep_positions (set of rounded positions)."""
    n = tri_count(ob)
    if n <= target: return n
    src = duplicate(ob, ob.name + '_src')
    if normals: weld(ob)
    co, _ = mesh_arrays(ob)
    keep = [i for i in range(len(co)) if tuple(np.round(co[i], 4)) in keep_positions]
    activate(ob)
    mod = ob.modifiers.new('d', 'DECIMATE')
    mod.ratio = max(0.01, target / max(1, tri_count(ob))); mod.use_collapse_triangulate = True
    if keep:
        vg = ob.vertex_groups.new(name='keep'); vg.add(keep, 1.0, 'REPLACE')
        mod.vertex_group = 'keep'; mod.invert_vertex_group = True; mod.vertex_group_factor = 20.0
    bpy.ops.object.modifier_apply(modifier=mod.name)
    snap_strays(ob, src)
    if normals: transfer_normals(ob, src)
    bpy.data.objects.remove(src, do_unlink=True)
    return tri_count(ob)

def clean_slots(ob):
    activate(ob)
    try: bpy.ops.object.material_slot_remove_unused()
    except Exception as e: log('slot cleanup', e)

OBJ = {}
OBJ['body'] = build_object('SM_' + ID, BODY, glass=False)
OBJ['glass'] = build_object('SM_%s_Glass' % ID, BODY, glass=True)
if 'front' in WHEELS: OBJ['wheel'] = build_object('SM_%s_Wheel' % ID, WHEELS['front']['chunks'], in_wheel=True)
if 'rear' in WHEELS: OBJ['wheel_rear'] = build_object('SM_%s_WheelRear' % ID, WHEELS['rear']['chunks'], in_wheel=True)
for name, s in SPINNERS.items():
    OBJ[name.lower()] = build_object('SM_%s_%s' % (ID, name), s['chunks'])
OBJ = {k: v for k, v in OBJ.items() if v is not None}
log('built', {k: tri_count(v) for k, v in OBJ.items()})


# ----------------------------------------------------------------------------------------------- visibility
def face_kind_mask(ob, kinds):
    me = ob.data
    mi = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('material_index', mi)
    lut = np.array([SLOTS.get(m.name, {}).get('kind') in kinds if m is not None else False for m in me.materials] + [False], bool)
    return lut[np.clip(mi, 0, len(lut) - 1)]

def exterior_mask(objs, see_through=('masked',), test=None, ground=True, below=False, back=False, levels=False, strict=False):
    """Per object: which faces can be seen from outside, from above the horizon.
    Faces whose material kind is in see_through do not block the view; test = per-object masks of faces to evaluate.
    levels: return 2 = seen directly, 1 = seen only through faces that show the viewer their back (front test: any
    such face; back test: one that is itself still to be judged), 0 = not seen. strict: every such face counts."""
    verts = []; tris = []; spans = []; solid = []; base = 0
    for ob in objs:
        me = ob.data
        co = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
        idx = np.empty(len(me.polygons) * 3, np.int32); me.polygons.foreach_get('vertices', idx); idx = idx.reshape(-1, 3)
        verts.append(co); tris.append(idx + base); spans.append(len(idx)); base += len(co)
        solid.append(~face_kind_mask(ob, see_through))
    V = np.vstack(verts).astype(np.float64); Tn = np.vstack(tris); solid = np.concatenate(solid)
    todo = np.concatenate(test) if test is not None else np.ones(len(Tn), bool)
    allv = V.tolist(); allt = Tn[solid].tolist()
    two_sided = np.concatenate([face_kind_mask(ob, ('glass',)) for ob in objs])[solid].tolist() + [True, True]   # + the ground
    pending = (todo[solid].tolist() if back and not strict else [True] * int(solid.sum())) + [False, False]
    if ground:
        g = len(allv); s = 200.0
        allv += [[-s, -s, -0.01], [s, -s, -0.01], [s, s, -0.01], [-s, s, -0.01]]; allt += [[g, g + 1, g + 2], [g, g + 2, g + 3]]
    bvh = BVHTree.FromPolygons(allv, allt, all_triangles=True, epsilon=0.0)
    dirs = [(0, 0, 1.0)]
    for el, count in ((8, 16), (25, 14), (50, 10), (72, 6)):
        for i in range(count):
            az = 2 * math.pi * (i + 0.5 * (el % 3)) / count; e = math.radians(el)
            dirs.append((math.cos(az) * math.cos(e), math.sin(az) * math.cos(e), math.sin(e)))
    if below:
        dirs.append((0, 0, -1.0))
        for el, count in ((-12, 10), (-45, 8)):
            for i in range(count):
                az = 2 * math.pi * i / count; e = math.radians(el)
                dirs.append((math.cos(az) * math.cos(e), math.sin(az) * math.cos(e), math.sin(e)))
    D = np.array(dirs)
    a, b, c = V[Tn[:, 0]], V[Tn[:, 1]], V[Tn[:, 2]]
    fn = np.cross(b - a, c - a); ln = np.linalg.norm(fn, axis=1, keepdims=True); fn = fn / np.maximum(ln, 1e-12)
    if back: fn = -fn                                                # look at the faces from behind
    cen = (a + b + c) / 3 + fn * 0.002
    vis = np.zeros(len(Tn), np.int8)
    cast = bvh.ray_cast; near = bvh.find_nearest_range
    Dl = [Vector(d) for d in dirs]
    def escapes(o, d):
        """Does a viewer far away in direction d see point o? A face between them hides it only if it shows the viewer
        its front (or is glass): the engine does not draw backs, so the view goes through those. 2 = yes, 1 = yes but
        through a pending face, 0 = no."""
        level = 2
        for _ in range(12):
            loc, nrm, k, _dist = cast(o, d, 60.0)
            if loc is None: return level
            if two_sided[k] or nrm.dot(d) > 0: return 0
            for h in near(loc, 0.0001):                              # two sides of one sheet in the same place: the cast
                if h[2] != k and (two_sided[h[2]] or h[1].dot(d) > 0): return 0     # returns either, the other one hides
            if pending[k]: level = 1
            o = loc + d * 0.0002
        return 0
    for i in np.nonzero(todo)[0]:
        dt = fn[i] @ D.T
        o = Vector(cen[i])
        if back:                                                     # a twin facing the other way already covers this side
            f = Vector(fn[i]); c0 = o - f * 0.002; covered = False
            for h in bvh.find_nearest_range(c0, 0.0004):
                if h[1].dot(f) <= 0.9: continue
                off = h[0] - c0                                      # a twin lies over the centre; a neighbour in the same
                if (off - f * off.dot(f)).length < 0.00002:          # surface only touches the face at its edge
                    covered = True; break
            if not covered and not strict:                           # ... or the real skin lies a little behind it: the
                h = cast(c0 - f * 0.00005, -f, 0.05)                 # viewer looks through this back and sees that one
                covered = h[0] is not None and h[1].dot(f) > 0.7
            if covered: continue
        best = 0
        for j in np.argsort(-dt):
            if dt[j] < 0.08: break
            e = escapes(o, Dl[j])
            if e > best:
                best = e
                if e == 2 or not levels: break
        vis[i] = best
    out = []; start = 0
    for n in spans:
        out.append(vis[start:start + n] if levels else vis[start:start + n] > 0); start += n
    return out

if OPT.get('cabin'):                                                # the inside for whoever looks out of it (cabin.py), and nothing else
    exec(compile(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'cabin.py'), encoding='utf-8').read(), 'cabin.py', 'exec'))
    sys.stdout.flush(); os._exit(0)

t = time.time()
shell = [OBJ['body']] + ([OBJ['glass']] if 'glass' in OBJ else [])
VIS_LEVEL = exterior_mask(shell, levels=True)                        # glass opaque, decals see-through
VIS = [v > 0 for v in VIS_LEVEL]
log('visibility %.1fs: body %d/%d visible' % (time.time() - t, int(VIS[0].sum()), len(VIS[0])))
t = time.time()
VIS_IN = exterior_mask(shell, see_through=('masked', 'glass'), test=[~v for v in VIS], ground=False, below=True)[0] | VIS[0]
log('through glass / from below %.1fs: body %d visible' % (time.time() - t, int(VIS_IN.sum())))

# Faces that show their back to the outside would be holes with back-face culling: turn them, or add the other side
# when the front is needed as well (seen through the glass). Outside in: a back that is only seen through another
# back waits until that one is settled, because turning the outer face hides everything behind it.
def fix_backfaces():
    global VIS_IN
    import bmesh
    global LOW_VIS, LOW_TURN
    body = shell[0]
    none = [np.zeros(len(v), bool) for v in VIS[1:]]
    # The far-distance model takes the outermost layer whichever way it faces: one sheet instead of layers that show
    # through each other, which is all a few thousand triangles can carry.
    outer = VIS_LEVEL[0] == 2
    outer_back = exterior_mask(shell, test=[~outer] + none, back=True, levels=True, strict=True)[0] == 2
    flipped = np.zeros(len(outer), bool)
    # Candidates: every face that is not seen directly. One that is seen only through other backs may itself show its
    # back (inward-wound skin on both sides of a car sees out through its mirror image).
    todo = VIS_LEVEL[0] < 2; turned = doubled = 0
    for rnd in range(8):
        level = exterior_mask(shell, test=[todo] + none, back=True, levels=True)[0]
        if not level.any(): break
        direct = level == 2
        pick = direct if direct.any() and rnd < 7 else level > 0
        double = pick & VIS_IN; flip = pick & ~VIS_IN
        bm = bmesh.new(); bm.from_mesh(body.data); bm.faces.ensure_lookup_table()
        faces = list(bm.faces)
        turn = [f for f, k in zip(faces, flip) if k]
        extra = []
        if double.any():
            ret = bmesh.ops.duplicate(bm, geom=[f for f, k in zip(faces, double) if k])
            extra = [g for g in ret['geom'] if isinstance(g, bmesh.types.BMFace)]
        bmesh.ops.reverse_faces(bm, faces=turn + extra)
        if extra:                                                    # keep the two sides a hair apart: exactly coincident
            bm.normal_update()                                       # faces are a coin toss for ray tracers and shadow maps
            for v in {v for f in extra for v in f.verts}: v.co += v.normal * 0.00005
        bm.to_mesh(body.data); bm.free(); body.data.update()
        more = np.ones(len(extra), bool)
        VIS[0] = np.concatenate([VIS[0] | flip, more]); VIS_IN = np.concatenate([VIS_IN | flip, more])
        turned += int(flip.sum()); doubled += len(extra)
        flipped = np.concatenate([flipped | flip, ~more])
        todo = np.concatenate([(level > 0) & ~pick, ~more])
        if not todo.any(): break
    pad = np.zeros(len(VIS[0]) - len(outer), bool)
    LOW_VIS = np.concatenate([outer | outer_back, pad]); LOW_TURN = np.concatenate([outer_back, pad]) & ~flipped
    if not turned and not doubled: return
    log('back faces exposed to the outside: %d turned, %d given a second side' % (turned, doubled))
    NOTES.append('%d exposed back faces repaired' % (turned + doubled))
    # what was seen only through a back that has now been turned is hidden after all
    n = len(VIS_LEVEL[0]); cand = np.zeros(len(VIS[0]), bool); cand[:n] = VIS_LEVEL[0] == 1
    if cand.any():
        still = exterior_mask(shell, test=[cand] + none)[0]
        gone = cand & ~still
        if gone.any():
            inside = exterior_mask(shell, see_through=('masked', 'glass'), test=[gone] + none, ground=False, below=True)[0]
            VIS[0] = VIS[0] & ~gone; VIS_IN = VIS_IN & ~(gone & ~inside)
            log('seen only through a face that was turned: %d faces hidden after all (%d still seen through glass)' % (int(gone.sum()), int((gone & inside).sum())))
LOW_VIS = VIS_LEVEL[0] == 2; LOW_TURN = np.zeros(len(LOW_VIS), bool)
if not OPT.get('keep_backfaces'): fix_backfaces()

def fix_shading_normals(ob):
    """A face is only ever seen from its front, so a shading normal that points to the other side lights it as if from
    behind (black). Mods carry such normals on mirrored parts, and turned faces get them: point them to the front."""
    me = ob.data
    if not len(me.polygons) or len(me.loops) != 3 * len(me.polygons): return
    co = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3).astype(np.float64)
    idx = np.empty(len(me.polygons) * 3, np.int32); me.polygons.foreach_get('vertices', idx); idx = idx.reshape(-1, 3)
    fn = np.cross(co[idx[:, 1]] - co[idx[:, 0]], co[idx[:, 2]] - co[idx[:, 0]])
    fn /= np.maximum(np.linalg.norm(fn, axis=1, keepdims=True), 1e-20)
    cn = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get('vector', cn); cn = cn.reshape(-1, 3)
    ls = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_start', ls)
    face = np.empty(len(me.loops), np.int64)
    for k in range(3): face[ls + k] = np.arange(len(ls))
    wrong = (cn * fn[face]).sum(1) < -0.2
    if not wrong.any(): return
    cn[wrong] *= -1
    # Blender keeps one normal per smooth fan of corners. The two sides of a sheet that share their corners are one
    # fan, and would get the average of an outward and an inward normal: fence those faces off with sharp edges.
    le = np.empty(len(me.loops), np.int32); me.loops.foreach_get('edge_index', le)
    sharp = np.zeros(len(me.edges), bool); me.edges.foreach_get('use_edge_sharp', sharp)
    sharp[le[(ls[np.unique(face[wrong])][:, None] + np.arange(3)).ravel()]] = True
    me.edges.foreach_set('use_edge_sharp', sharp)
    me.normals_split_custom_set(cn.tolist())
    log(ob.name, 'shading normals pointed to the front on %d face corners' % int(wrong.sum()))

def join(a, b):
    activate(a); b.select_set(True)
    bpy.ops.object.join()
    return bpy.context.view_layer.objects.active

# Low LOD: exterior shell (glass included, opaque in game), welded and decimated.
def mesh_arrays(ob):
    me = ob.data
    co = np.empty(len(me.vertices) * 3, np.float32); me.vertices.foreach_get('co', co)
    idx = np.empty(len(me.polygons) * 3, np.int32); me.polygons.foreach_get('vertices', idx)
    return co.reshape(-1, 3).astype(np.float64), idx.reshape(-1, 3)

def solid_bvh(objs, masks=None, kinds=('masked',)):
    """BVH of the faces that are not see-through decals (optionally only where the per-object mask is True)."""
    verts = []; tris = []; base = 0
    for k, ob in enumerate(objs):
        co, idx = mesh_arrays(ob)
        sel = ~face_kind_mask(ob, kinds) if kinds else np.ones(len(idx), bool)
        if masks is not None: sel &= masks[k]
        verts.append(co); tris.append(idx[sel] + base); base += len(co)
    T = np.vstack(tris)
    if not len(T): return None
    return BVHTree.FromPolygons(np.vstack(verts).tolist(), T.tolist(), all_triangles=True)

def keep_faces(ob, mask):
    import bmesh
    bm = bmesh.new(); bm.from_mesh(ob.data); bm.faces.ensure_lookup_table()
    dead = [f for f, k in zip(bm.faces, mask) if not k]
    if dead: bmesh.ops.delete(bm, geom=dead, context='FACES')
    bm.to_mesh(ob.data); bm.free(); ob.data.update()

def split_faces(ob, mask, name):
    """Move the faces where mask is True into a new object; returns it."""
    import bmesh
    other = duplicate(ob, name)
    for target, kill in ((ob, mask), (other, ~mask)):
        bm = bmesh.new(); bm.from_mesh(target.data); bm.faces.ensure_lookup_table()
        dead = [f for f, k in zip(bm.faces, kill) if k]
        bmesh.ops.delete(bm, geom=dead, context='FACES')
        bm.to_mesh(target.data); bm.free(); target.data.update()
    return other

def island_sizes(ob):
    """Per face: bounding-box diagonal (metres) of the connected piece it belongs to."""
    co, idx = mesh_arrays(ob)
    if not len(idx): return np.zeros(0)
    parent = list(range(len(co)))
    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]; x = parent[x]
        return x
    for a, b, c in idx.tolist():
        ra = find(a); rb = find(b)
        if rb != ra: parent[rb] = ra
        rc = find(c)
        if rc != ra: parent[rc] = ra
    lab = np.array([find(i) for i in range(len(co))])
    used = np.unique(idx)
    _, inv = np.unique(lab[used], return_inverse=True)
    k = inv.max() + 1
    lo = np.full((k, 3), np.inf); hi = np.full((k, 3), -np.inf)
    np.minimum.at(lo, inv, co[used]); np.maximum.at(hi, inv, co[used])
    diag = np.zeros(len(co)); diag[used] = np.linalg.norm(hi - lo, axis=1)[inv]
    return diag[idx[:, 0]]

def limit_islands(ob, target):
    """Edge collapse cannot take a loose piece below a handful of triangles. When the pieces alone use up the budget, every
    one of them ends as a few huge triangles and the shape is gone. Keep only as many pieces (largest surface first) as
    leave most of the budget for shape."""
    co, idx = mesh_arrays(ob)
    if not len(idx): return
    parent = list(range(len(co)))
    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]; x = parent[x]
        return x
    for a, b, c in idx.tolist():
        ra = find(a); rb = find(b)
        if rb != ra: parent[rb] = ra
        rc = find(c)
        if rc != ra: parent[rc] = ra
    lab = np.array([find(i) for i in idx[:, 0].tolist()])
    _, isl = np.unique(lab, return_inverse=True)
    area = np.bincount(isl, weights=0.5 * np.linalg.norm(np.cross(co[idx[:, 1]] - co[idx[:, 0]], co[idx[:, 2]] - co[idx[:, 0]]), axis=1))
    k = max(40, int(target / float(OPT.get('low_piece_tris', 14))))
    if len(area) <= k: return
    keep = np.zeros(len(area), bool); keep[np.argsort(-area)[:k]] = True
    log('low: %d loose pieces, the %d largest kept (%.1f%% of the surface dropped)' % (len(area), k, 100 * area[~keep].sum() / max(area.sum(), 1e-9)))
    keep_faces(ob, keep[isl])

def reduce_loose(ob, target):
    """Collapse-decimate to target. Collapse stalls on many tiny loose pieces, so the smallest of those are dropped."""
    target = max(int(target), 200)
    if tri_count(ob) <= target: return
    activate(ob)
    mod = ob.modifiers.new('d', 'DECIMATE'); mod.ratio = min(1.0, target / max(1, tri_count(ob))); mod.use_collapse_triangulate = True
    bpy.ops.object.modifier_apply(modifier=mod.name)
    n = tri_count(ob)
    slack = float(OPT.get('low_slack', 1.05))
    if n > target * slack:
        size = island_sizes(ob); order = np.sort(size)
        cut = min(float(order[n - int(target * slack)]), 0.30)
        keep_faces(ob, size > cut)
        log('low: loose pieces up to %.0f cm dropped, %d -> %d tris' % (cut * 100, n, tri_count(ob)))

def shrink_low(ob, target):
    """Boxy vehicles: a few big panels carry the shape and a mass of small parts carries the triangles.
    Leave the panels alone and take the reduction out of the rest."""
    target = int(target)
    if tri_count(ob) <= target: return ob
    limit_islands(ob, target)
    co, idx = mesh_arrays(ob)
    area = 0.5 * np.linalg.norm(np.cross(co[idx[:, 1]] - co[idx[:, 0]], co[idx[:, 2]] - co[idx[:, 0]]), axis=1)
    order = np.argsort(-area); n = min(len(order), int(0.4 * target))
    if n and area[order[:n]].sum() >= 0.6 * area.sum():
        fine = split_faces(ob, area < area[order[n - 1]], ob.name + '_fine')
        limit_islands(fine, target - tri_count(ob))
        reduce_loose(fine, target - tri_count(ob))
        return join(ob, fine)
    reduce_loose(ob, target)
    return ob

def make_low():
    body = shell[0]
    # decals that lie on a panel are handled apart: decimated on their own and then laid back onto the decimated shell
    lv = [LOW_VIS] + VIS[1:]
    overlay = np.zeros(len(lv[0]), bool)
    masked = face_kind_mask(body, ('masked',)) & lv[0]
    if masked.any():
        bvh = solid_bvh(shell, lv)
        co, idx = mesh_arrays(body)
        if bvh is not None:
            vs = np.unique(idx[masked]); near = np.zeros(len(co), bool)
            for v in vs: near[v] = bvh.find_nearest(Vector(co[v]), 0.012)[0] is not None
            overlay = masked & (near[idx].sum(1) >= 2)
    parts = []
    for k, ob in enumerate(shell):
        cp = duplicate(ob, ob.name + '_shell')
        if k == 0 and LOW_TURN.any():
            import bmesh
            bm = bmesh.new(); bm.from_mesh(cp.data); bm.faces.ensure_lookup_table()
            bmesh.ops.reverse_faces(bm, faces=[f for f, t in zip(bm.faces, LOW_TURN) if t])
            bm.to_mesh(cp.data); bm.free(); cp.data.update()
        keep_faces(cp, (lv[k] & ~overlay) if k == 0 else lv[k])
        parts.append(cp)
    activate(parts[0])
    for p in parts: p.select_set(True)
    if len(parts) > 1: bpy.ops.object.join()
    low = bpy.context.view_layer.objects.active
    low.name = 'SM_%s_Low' % ID; low.data.name = low.name
    dec = None; nd = 0
    if overlay.any():
        dec = duplicate(body, 'low_decal'); keep_faces(dec, overlay)
        nd = min(tri_count(dec), int(BUDGET_LOW * 0.3))
    src = duplicate(low, 'low_src')
    if OPT.get('low_debug'):                                         # the shell before reduction, for experiments
        activate(low); bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, 'low_shell.blend'), copy=True)
    # Mods are built from many loose sheets, and edge collapse tears a mesh apart along every open border. A weld of a few
    # millimetres joins the sheets; the edges it leaves shared by three or more faces are cut open again (split_fins),
    # because edge collapse refuses to touch those and would stall far above the target.
    wide = float(OPT.get('low_weld', 0.004))
    weld(low, wide)
    target = BUDGET_LOW - nd
    if tri_count(low) > target:                                      # flat areas first: costs no shape
        activate(low)
        mod = low.modifiers.new('p', 'DECIMATE'); mod.decimate_type = 'DISSOLVE'; mod.angle_limit = math.radians(4.0); mod.delimit = {'MATERIAL', 'UV'}
        bpy.ops.object.modifier_apply(modifier=mod.name)
        mod = low.modifiers.new('t', 'TRIANGULATE'); bpy.ops.object.modifier_apply(modifier=mod.name)
    size = island_sizes(low)
    keep_faces(low, size >= 0.03)                                    # bolts, LEDs, badges
    if tri_count(low) > target:
        # Two-sided sheets (the same three corners wound both ways) block edge collapse once welded: reduce each side apart.
        _, idx = mesh_arrays(low)
        _, first = np.unique(np.sort(idx, axis=1), axis=0, return_index=True)
        twin = np.ones(len(idx), bool); twin[first] = False
        name = low.name
        if twin.any():
            back = split_faces(low, twin, 'low_back'); n1, n2 = tri_count(low), tri_count(back)
            if wide > 0.0005: log('low: fins cut open', split_fins(low), split_fins(back))
            low = shrink_low(low, target * n1 / (n1 + n2)); back = shrink_low(back, target * n2 / (n1 + n2))
            low = join(low, back)
        else:
            if wide > 0.0005: log('low: fins cut open', split_fins(low))
            low = shrink_low(low, target)
        low.name = name; low.data.name = name
    snap_strays(low, src, 0.05)
    transfer_normals(low, src)
    bpy.data.objects.remove(src, do_unlink=True)
    log('low shell', tri_count(low), 'of target', BUDGET_LOW - nd, ' decals', tri_count(dec) if dec is not None else 0, '->', nd)
    if dec is not None:
        dsrc = duplicate(dec, 'low_decal_src')
        weld(dec, 0.0005)
        if tri_count(dec) > nd:
            activate(dec)
            mod = dec.modifiers.new('d', 'DECIMATE'); mod.ratio = nd / max(1, tri_count(dec)); mod.use_collapse_triangulate = True
            bpy.ops.object.modifier_apply(modifier=mod.name)
        snap_strays(dec, dsrc, 0.05)
        bvh = solid_bvh([low], kinds=())
        me = dec.data; n = len(me.vertices)
        co = np.empty(n * 3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3).astype(np.float64)
        vn = np.empty(n * 3, np.float32); me.vertices.foreach_get('normal', vn); vn = vn.reshape(-1, 3)
        for i in range(n):
            loc, nrm, _, _ = bvh.find_nearest(Vector(co[i]), 0.1)
            if loc is None: continue
            if nrm.dot(Vector(vn[i])) < 0: nrm = -nrm
            co[i] = loc + nrm * 0.012
        me.vertices.foreach_set('co', co.astype(np.float32).ravel()); me.update()
        transfer_normals(dec, dsrc)
        bpy.data.objects.remove(dsrc, do_unlink=True)
        name = low.name
        low = join(low, dec); low.name = name; low.data.name = name
    clean_slots(low)
    return low

OBJ['low'] = make_low()
log('low', tri_count(OBJ['low']))

# Budgets. The body keeps what is visible from outside untouched and thins hidden geometry first.
def tuck_behind(ob, skin, reach, margin):
    """Decimation lets hidden geometry drift out through the outer skin. Push its vertices back to `margin` behind the
    skin and drop the faces that still stick out. The skin's face normals point outward (they were seen from outside)."""
    me = ob.data
    if not len(me.polygons): return 0, 0
    co, idx = mesh_arrays(ob)
    near = skin.find_nearest; moved = 0
    for i in range(len(co)):
        p = Vector(co[i]); loc, nrm, _, _ = near(p, reach)
        if loc is None: continue
        d = (p - loc).dot(nrm)
        if d > -margin:
            co[i] = p - nrm * (d + margin); moved += 1
    me.vertices.foreach_set('co', co.astype(np.float32).ravel()); me.update()
    a, b, c = co[idx[:, 0]], co[idx[:, 1]], co[idx[:, 2]]
    dead = np.zeros(len(idx), bool)
    for pts in (a, b, c, (a + b) / 2, (b + c) / 2, (c + a) / 2, (a + b + c) / 3):
        for i in np.nonzero(~dead)[0]:
            p = Vector(pts[i]); loc, nrm, _, _ = near(p, reach)
            if loc is not None and (p - loc).dot(nrm) > 0.0: dead[i] = True
    if dead.any(): keep_faces(ob, ~dead)
    return moved, int(dead.sum())

if tri_count(OBJ['body']) > BUDGET_BODY:
    before = tri_count(OBJ['body'])
    body = OBJ['body']; name = body.name
    inside = split_faces(body, ~VIS_IN, 'inside')                    # never seen: thin hard
    keep = VIS[0][VIS_IN]                                            # body now holds VIS_IN faces, in order
    cabin = split_faces(body, ~keep, 'cabin')                        # seen through glass only: thin moderately
    na, nb, nc = tri_count(body), tri_count(cabin), tri_count(inside)
    floor_b, floor_c = int(nb * 0.10), int(nc * 0.03)                # the least the interior tiers get
    if na > BUDGET_BODY - floor_b - floor_c:
        # the outer skin itself has to shrink: thin the finely tessellated areas, leave coarse panels alone
        co, idx = mesh_arrays(body)
        area = 0.5 * np.linalg.norm(np.cross(co[idx[:, 1]] - co[idx[:, 0]], co[idx[:, 2]] - co[idx[:, 0]]), axis=1)
        coarse = np.unique(idx[area > 6 * np.median(area)])
        me = body.data; pos_before = {tuple(np.round(co[i], 4)) for i in coarse}
        decimate_protected(body, BUDGET_BODY - floor_b - floor_c, pos_before); na = tri_count(body)
    rest = BUDGET_BODY - na
    tc = min(nc, max(floor_c, int(rest * 0.25)))
    tb = min(nb, max(floor_b, rest - tc))
    if nb: decimate(cabin, tb)
    if nc: decimate(inside, tc)
    skin = solid_bvh([body] + ([OBJ['glass']] if 'glass' in OBJ else []))
    moved = removed = 0
    if skin is not None and not OPT.get('no_tuck'):
        for ob, reach, margin in ((cabin, 0.03, 0.003), (inside, 0.06, 0.010)):
            m, r = tuck_behind(ob, skin, reach, margin); moved += m; removed += r
    probe = [body] + ([OBJ['glass']] if 'glass' in OBJ else []) + [cabin, inside]
    flags = [np.zeros(len(o.data.polygons), bool) for o in probe]
    flags[-1][:] = True; flags[-2][:] = True
    poke = exterior_mask(probe, test=flags)
    for ob, mask in ((cabin, poke[-2]), (inside, poke[-1])):
        if mask.any():
            keep_faces(ob, ~mask); removed += int(mask.sum())
    log('thinned geometry tucked behind the outer skin: %d vertices moved, %d faces removed' % (moved, removed))
    body = join(body, cabin); body = join(body, inside)
    OBJ['body'] = body; body.name = name; body.data.name = name
    log('body decimated', before, '->', tri_count(body), '(exterior %d kept, cabin %d->%d, hidden %d->%d)' % (na, nb, tb, nc, tc))
if 'glass' in OBJ and tri_count(OBJ['glass']) > OPT.get('glass_tris', 20000):
    log('glass decimated ->', decimate(OBJ['glass'], OPT.get('glass_tris', 20000)))
for key in ('wheel', 'wheel_rear'):
    if key in OBJ and tri_count(OBJ[key]) > BUDGET_WHEEL:
        before = tri_count(OBJ[key]); log(key, 'decimated', before, '->', decimate(OBJ[key], BUDGET_WHEEL))
for key in ('rotor', 'tailrotor', 'prop'):
    if key in OBJ and tri_count(OBJ[key]) > BUDGET_PART:
        log(key, 'decimated ->', decimate(OBJ[key], BUDGET_PART))
if 'wheel' in OBJ:
    wl = duplicate(OBJ['wheel'], 'SM_%s_WheelLow' % ID)
    decimate(wl, OPT.get('wheel_low_tris', 1500)); OBJ['wheel_low'] = wl
for ob in OBJ.values():
    fix_shading_normals(ob); clean_slots(ob)


# ----------------------------------------------------------------------------------------------- textures out
USED = set()
for ob in OBJ.values():
    for m in ob.data.materials:
        if m is not None: USED.add(m.name)
MANIFEST_MATS = []
def write_tex(tex, fname, keep_alpha, limit, over=None):
    px = tex.px
    if over is not None:                                             # livery composited over the paint colour
        a = px[..., 3:4].astype(np.float32) / 255
        base = np.array([c * 255 for c in over], np.float32)
        rgb = px[..., :3].astype(np.float32) * a + base * (1 - a)
        px = np.dstack([rgb.astype(np.uint8), np.full(px.shape[:2] + (1,), 255, np.uint8)])
    px = shrink(px, limit)
    png_write(os.path.join(OUT, fname), px if keep_alpha else np.ascontiguousarray(px[..., :3]))

for slot in sorted(USED):
    info = SLOTS[slot]; tex = info.get('tex'); entry = {'slot': slot, 'kind': info['kind'], 'texture': None, 'normal': None}
    if info.get('color'): entry['color'] = info['color']
    if info.get('opacity') is not None: entry['opacity'] = info['opacity']
    if info.get('livery'): entry['livery'] = True
    if info.get('uvset'): entry['source_uv'] = 'TexCoord1'
    if info.get('generated') == 'plate':
        px = np.zeros((32, 128, 3), np.uint8); px[:] = (246, 200, 0); px[:2] = px[-2:] = 20; px[:, :2] = px[:, -2:] = 20
        png_write(os.path.join(OUT, 'plate.png'), px); entry['texture'] = 'plate.png'
    elif tex is not None:
        big = info.get('livery') or (info['kind'] == 'textured' and max(tex.w, tex.h) >= 2048 and tex.sat_frac > 0.04)
        fname = safe(tex.name) + '.png'
        write_tex(tex, fname, info['kind'] == 'masked', 2048 if big else 1024, info.get('over'))
        entry['texture'] = fname
        if info['kind'] == 'masked': entry['alpha'] = True
        nt = info.get('normal')
        if nt is not None and info['kind'] in ('textured', 'masked'):
            nname = safe(tex.name) + '_n.png'
            write_tex(nt, nname, False, 1024); entry['normal'] = nname
    MANIFEST_MATS.append(entry)
log('materials', [m['slot'] for m in MANIFEST_MATS])


# ----------------------------------------------------------------------------------------------- export
FILES = {}
def export(key, suffix):
    ob = OBJ.get(key)
    if ob is None: return
    fname = 'SM_%s%s.fbx' % (ID, suffix)
    ob.name = fname[:-4]
    activate(ob)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, fname), use_selection=True, object_types={'MESH'}, bake_anim=False, path_mode='STRIP')
    FILES[key] = fname
for key, suffix in (('body', ''), ('glass', '_Glass'), ('wheel', '_Wheel'), ('wheel_rear', '_WheelRear'), ('wheel_low', '_WheelLow'),
                    ('rotor', '_Rotor'), ('tailrotor', '_TailRotor'), ('prop', '_Prop'), ('low', '_Low')):
    export(key, suffix)
# The doors apart (they swing open when he gets in), and the body without them. The closed model stays whole.
def door_mask(ob, which):
    att = ob.data.attributes.get('door')
    v = np.zeros(len(ob.data.polygons), np.int32)
    if att is not None: att.data.foreach_get('value', v)
    return v == which
DOORS = {}
if 'body' in OBJ and not OPT.get('no_doors'):
    pairs = ((1, 'left', 'door_dside_f', 'DoorL'), (2, 'right', 'door_pside_f', 'DoorR')) if CLS != 'bike' else ((3, 'steer', 'handlebars', 'Steer'),)
    for which, side, bone, suffix in pairs:
        mask = door_mask(OBJ['body'], which)
        if mask.sum() < 60 or bone not in BONE_BY_NAME: continue
        hinge = bone_pos(BONE_BY_NAME[bone]) - origin
        for src, tail in (('body', ''), ('glass', 'Glass')):
            if src not in OBJ: continue
            m = door_mask(OBJ[src], which)
            if m.sum() < 2: continue
            ob = duplicate(OBJ[src], 'door'); keep_faces(ob, m)
            ob.data.transform(Matrix.Translation(-Vector(hinge))); clean_slots(ob)
            OBJ['%s_%s' % (side, src)] = ob; export('%s_%s' % (side, src), '_' + suffix + tail)
        DOORS[side] = {'hinge': [round(float(x), 4) for x in hinge]}
    if DOORS:
        for src, tail in (('body', '_Open'), ('glass', '_OpenGlass')):
            if src not in OBJ: continue
            m = door_mask(OBJ[src], 0)
            if m.all() and src == 'glass' or not m.any(): continue
            ob = duplicate(OBJ[src], 'open'); keep_faces(ob, m); clean_slots(ob)
            OBJ['open_' + src] = ob; export('open_' + src, tail)
log('exported', FILES)


# ----------------------------------------------------------------------------------------------- manifest
def dims(objs):
    lo = np.array([1e9] * 3); hi = -lo
    for ob in objs:
        co = np.empty(len(ob.data.vertices) * 3, np.float32); ob.data.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
        if len(co): lo = np.minimum(lo, co.min(0)); hi = np.maximum(hi, co.max(0))
    return lo, hi
lo, hi = dims([OBJ[k] for k in ('body', 'glass') if k in OBJ])
r3 = lambda v: [round(float(x), 4) for x in v]
man = {'id': ID, 'title': CFG.get('title', ID), 'class': CLS, 'source_url': CFG.get('source_url'), 'author': CFG.get('author'),
       'mod_title': CFG.get('mod_title'), 'model': MODEL,
       'length': round(float(hi[0] - lo[0]), 3), 'width': round(float(hi[1] - lo[1]), 3), 'height': round(float(hi[2] - min(lo[2], 0.0)), 3),
       'bounds_min': r3(lo), 'bounds_max': r3(hi),
       'frame': {'forward': '+X', 'left': '+Y', 'up': '+Z', 'units': 'm', 'origin': {'car': 'ground, between axles', 'truck': 'ground, between axles', 'bike': 'ground, between axles',
                 'plane': 'ground under main gear', 'heli': 'ground under skids/gear', 'boat': 'waterline, centre'}[CLS]},
       'default_paint': CFG.get('default_paint', '#C8C8C8'), 'default_paint2': CFG.get('default_paint2', '#202020')}
if WHEELS:
    man['wheel_radius'] = round(WHEELS['front']['radius'], 4); man['wheel_width'] = round(WHEELS['front']['width'], 4)
    man['wheels'] = [r3(HUBS[k]) for k in HUB_KEYS]
    man['wheel_names'] = HUB_KEYS
    if 'rear' in WHEELS:
        man['wheel_radius_rear'] = round(WHEELS['rear']['radius'], 4); man['wheel_width_rear'] = round(WHEELS['rear']['width'], 4)
        man['wheel_mesh'] = [hub_wheel(k) for k in HUB_KEYS]
else:
    man['wheels'] = []
    if HUBS: man['gear_wheels'] = [r3(HUBS[k]) for k in HUB_KEYS]
if 'Rotor' in SPINNERS: man['rotor'] = {'hub': r3(SPINNERS['Rotor']['hub']), 'axis': [0, 0, 1]}
if 'TailRotor' in SPINNERS: man['tail_rotor'] = {'hub': r3(SPINNERS['TailRotor']['hub']), 'axis': [0, 1, 0]}
if 'Prop' in SPINNERS: man['prop'] = {'hubs': [r3(h) for h in PROP_HUBS], 'axis': [1, 0, 0]}
# Where things are on it: lamps, exhausts, the seat behind the wheel, the hinges. In the game frame, from the origin.
SPOT_RE = re.compile(r'^(seat_[dp]side_f|seat_f|steeringwheel|handlebars|headlight_[lr]|extralight_\d|taillight_[lr]|brakelight_[lrm]|reversinglight_[lr]|'
                     r'indicator_[lr][fr]|exhaust(_\d+)?|siren\d+|engine|bonnet|boot|windscreen|neon_[lrfb]|afterburner(_\d+)?|petrolcap|platelight)$')
man['spots'] = {b['name']: r3(bone_pos(i) - origin) for i, b in enumerate(BONES) if SPOT_RE.match(b['name'])}
if 'steeringwheel' in BONE_BY_NAME:
    w = np.array(BONES[BONE_BY_NAME['steeringwheel']]['world'].to_3x3()); man['wheel_axis'] = r3(FRAME3 @ w[:, 1])
if DOORS: man['doors'] = DOORS; man['door_style'] = OPT.get('door_style', 'swing')
man['materials'] = MANIFEST_MATS
man['files'] = FILES
man['triangles'] = {k: tri_count(OBJ[k]) for k in FILES}
man['notes'] = '; '.join([x for x in [CFG.get('notes', '')] + NOTES if x])
man['unskinned_parts'] = [{'bone': n[0], 'stored': n[1]} for n in SPACE_NOTES][:60]


# ----------------------------------------------------------------------------------------------- preview
def preview_material(slot):
    mat = MATS[slot]; info = SLOTS[slot]; kind = info['kind']
    try: mat.use_nodes = True
    except Exception: pass
    nt = mat.node_tree; nodes = nt.nodes
    bsdf = next((n for n in nodes if n.type == 'BSDF_PRINCIPLED'), None)
    if bsdf is None:
        nodes.clear(); bsdf = nodes.new('ShaderNodeBsdfPrincipled'); outn = nodes.new('ShaderNodeOutputMaterial')
        nt.links.new(bsdf.outputs[0], outn.inputs[0])
    def setv(name, v):
        if name in bsdf.inputs: bsdf.inputs[name].default_value = v
    def col(c): return tuple(srgb_to_lin(c)) + (1.0,)
    entry = next((m for m in MANIFEST_MATS if m['slot'] == slot), {})
    img = None
    if entry.get('texture'):
        img = nodes.new('ShaderNodeTexImage'); img.image = bpy.data.images.load(os.path.join(OUT, entry['texture']))
        nt.links.new(img.outputs['Color'], bsdf.inputs['Base Color'])
    if kind == 'paint': setv('Base Color', col(PAINT)); setv('Metallic', 0.35); setv('Roughness', 0.28); setv('Coat Weight', 1.0); setv('Coat Roughness', 0.05)
    elif kind == 'paint2': setv('Base Color', col(PAINT2)); setv('Metallic', 0.35); setv('Roughness', 0.3); setv('Coat Weight', 1.0)
    elif kind == 'glass':
        c = unhex(info['color']) if info.get('color') else [0.10, 0.13, 0.15]
        setv('Base Color', col(c) if info.get('color') else (0.02, 0.03, 0.035, 1)); setv('Roughness', 0.03); setv('Alpha', 0.55 if info.get('color') else 0.42); setv('Metallic', 0.0)
        setv('Specular IOR Level', 1.0)
    elif kind == 'chrome': setv('Base Color', (0.75, 0.75, 0.76, 1)); setv('Metallic', 1.0); setv('Roughness', 0.18)
    elif kind == 'rubber': setv('Base Color', (0.012, 0.012, 0.013, 1)); setv('Roughness', 0.85)
    elif kind == 'rim': setv('Base Color', (0.42, 0.43, 0.45, 1)); setv('Metallic', 0.9); setv('Roughness', 0.32)
    elif kind == 'trim': setv('Base Color', (0.02, 0.02, 0.022, 1)); setv('Roughness', 0.55)
    elif kind == 'emissive':
        if img is not None: nt.links.new(img.outputs['Color'], bsdf.inputs['Emission Color'])
        else: setv('Emission Color', (1, 1, 1, 1))
        setv('Emission Strength', 1.2); setv('Roughness', 0.3)
    elif kind == 'masked':
        if img is not None: nt.links.new(img.outputs['Alpha'], bsdf.inputs['Alpha'])
        setv('Roughness', 0.5)
    else: setv('Roughness', 0.5)
    if kind != 'glass':                                              # cull back faces like the game engine does
        outn = next((n for n in nodes if n.type == 'OUTPUT_MATERIAL'), None)
        if outn is not None:
            geo = nodes.new('ShaderNodeNewGeometry'); clear = nodes.new('ShaderNodeBsdfTransparent'); mix = nodes.new('ShaderNodeMixShader')
            # A shadow ray runs from the lit point to the lamp, so the lamp sees the other side of what it meets: for
            # those the test is the reverse (a face turned away from the lamp casts no shadow, as with shadow maps).
            path = nodes.new('ShaderNodeLightPath'); sub = nodes.new('ShaderNodeMath'); sub.operation = 'SUBTRACT'
            ab = nodes.new('ShaderNodeMath'); ab.operation = 'ABSOLUTE'
            nt.links.new(geo.outputs['Backfacing'], sub.inputs[0]); nt.links.new(path.outputs['Is Shadow Ray'], sub.inputs[1])
            nt.links.new(sub.outputs[0], ab.inputs[0])
            nt.links.new(ab.outputs[0], mix.inputs[0]); nt.links.new(bsdf.outputs[0], mix.inputs[1])
            nt.links.new(clear.outputs[0], mix.inputs[2]); nt.links.new(mix.outputs[0], outn.inputs['Surface'])

def instance(key, name, loc, flip=False, parent_rot=None):
    src = OBJ.get(key)
    if src is None: return None
    ob = bpy.data.objects.new(name, src.data); SCENE.collection.objects.link(ob)
    ob.location = Vector([float(x) for x in loc])
    if flip: ob.rotation_euler = (0, 0, math.pi)
    return ob

def probe_pixels(cam, cam_data, w, h, fname):
    """Debug (--opt probe_px=[[x,y],[x,y,"preview_rear.png"],...]): what lies along the view ray through preview
    pixels, nearest first."""
    pts = [p[:2] for p in OPT['probe_px'] if (p[2] if len(p) > 2 else 'preview.png') == fname]
    if not pts: return
    for key in ('body', 'glass'):
        if key not in OBJ: continue
        me = OBJ[key].data; co, idx = mesh_arrays(OBJ[key])
        bvh = BVHTree.FromPolygons(co.tolist(), idx.tolist(), all_triangles=True, epsilon=0.0)
        tr, br, bl, tl = [cam.matrix_world @ v for v in cam_data.view_frame(scene=SCENE)]
        cn = np.empty(len(me.loops) * 3, np.float32); me.corner_normals.foreach_get('vector', cn); cn = cn.reshape(-1, 3)
        for px, py in pts:
            target = tl + (tr - tl) * ((px + 0.5) / w) + (bl - tl) * ((py + 0.5) / h)
            d = (target - cam.location).normalized(); o = cam.location.copy(); seq = []
            for _ in range(6):
                loc, nrm, k, _dist = bvh.ray_cast(o, d, 200.0)
                if loc is None: break
                poly = me.polygons[k]; m = me.materials[poly.material_index]
                shade = Vector(cn[poly.loop_start].tolist())
                seq.append('%s %s shade%+.2f z=%.3f' % (m.name[:18] if m else '-', 'front' if nrm.dot(d) < 0 else 'BACK', -shade.dot(d), loc.z))
                if nrm.dot(d) > 0 and len(seq) == 1:
                    cen = poly.center; hh = bvh.ray_cast(cen + nrm * 0.00005, nrm, 0.05)
                    seq.append('[n=(%.2f %.2f %.2f) area=%.1fcm2 c=(%.3f %.3f %.3f) ahead=%s]' % (nrm.x, nrm.y, nrm.z, poly.area * 1e4, cen.x, cen.y, cen.z,
                               'none' if hh[0] is None else '%.1fmm dot%+.2f' % (hh[3] * 1000, hh[1].dot(nrm))))
                o = loc + d * 0.000002
            log('probe', key, (px, py), ' | '.join(seq))

def render_previews():
    for slot in list(MATS):
        if slot in SLOTS:
            try: preview_material(slot)
            except Exception as e: log('preview material failed', slot, e)
    # Where a surface has two sides (twin faces, one culled from any viewpoint) the ray tracer may pass the culled one
    # and miss its twin at the same depth; an engine never draws the culled one at all. For the pictures only, push
    # every face 0.3 mm to the side it faces, so the one that is drawn is also the one in front.
    for key in ('body', 'low'):
        mod = OBJ[key].modifiers.new('pv_apart', 'DISPLACE')
        mod.direction = 'NORMAL'; mod.mid_level = 0.0; mod.strength = 0.0003
    OBJ['low'].hide_render = True
    if 'wheel_low' in OBJ: OBJ['wheel_low'].hide_render = True
    for key in ('wheel', 'wheel_rear'):
        if key in OBJ: OBJ[key].hide_render = True
    for k in HUB_KEYS:
        if not WHEELS: break
        which = 'wheel_rear' if hub_wheel(k) == 'rear' else 'wheel'
        instance(which, 'pv_wheel_' + k, HUBS[k], flip=(k[0] == 'r' and len(k) > 1))
    for name, s in SPINNERS.items():
        ob = OBJ.get(name.lower())
        if ob is None: continue
        if name == 'Prop':
            ob.hide_render = True
            for i, h in enumerate(PROP_HUBS): instance('prop', 'pv_prop_%d' % i, h)
        else:
            ob.location = Vector([float(x) for x in s['hub']])
    # stage
    SCENE.render.engine = 'CYCLES'
    cy = SCENE.cycles; cy.samples = OPT.get('samples', 40); cy.use_denoising = True; cy.device = 'CPU'
    cy.transparent_max_bounces = 48                                  # culled back faces are rendered as transparent
    try: cy.denoiser = 'OPENIMAGEDENOISE'
    except Exception: pass
    SCENE.render.film_transparent = False
    SCENE.view_settings.view_transform = 'Standard'
    try: SCENE.view_settings.look = 'None'
    except Exception: pass
    world = bpy.data.worlds.new('studio'); SCENE.world = world
    try: world.use_nodes = True
    except Exception: pass
    wn = world.node_tree; wn.nodes.clear()
    bg = wn.nodes.new('ShaderNodeBackground'); wo = wn.nodes.new('ShaderNodeOutputWorld'); sky = wn.nodes.new('ShaderNodeTexGradient')
    tc = wn.nodes.new('ShaderNodeTexCoord'); mp = wn.nodes.new('ShaderNodeMapping'); ramp = wn.nodes.new('ShaderNodeValToRGB')
    mp.inputs['Rotation'].default_value = (0, -math.pi / 2, 0)
    ramp.color_ramp.elements[0].position = 0.35; ramp.color_ramp.elements[0].color = (0.55, 0.57, 0.60, 1)
    ramp.color_ramp.elements[1].position = 0.75; ramp.color_ramp.elements[1].color = (1.0, 1.0, 1.0, 1)
    wn.links.new(tc.outputs['Generated'], mp.inputs['Vector']); wn.links.new(mp.outputs['Vector'], sky.inputs['Vector'])
    wn.links.new(sky.outputs['Color'], ramp.inputs['Fac']); wn.links.new(ramp.outputs['Color'], bg.inputs['Color'])
    bg.inputs['Strength'].default_value = 0.9
    wn.links.new(bg.outputs[0], wo.inputs[0])
    size = float(max(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]))
    centre = Vector(((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (max(lo[2], 0) + hi[2]) / 2))
    floor_z = 0.0 if CLS != 'boat' else float(lo[2]) - 0.02
    bpy.ops.mesh.primitive_plane_add(size=size * 40, location=(0, 0, floor_z - 0.002))
    floor = bpy.context.object; fm = bpy.data.materials.new('pv_floor'); floor.data.materials.append(fm)
    try: fm.use_nodes = True
    except Exception: pass
    fb = next(n for n in fm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    fb.inputs['Base Color'].default_value = (0.36, 0.37, 0.39, 1); fb.inputs['Roughness'].default_value = 0.45
    if CLS == 'boat':
        bpy.ops.mesh.primitive_plane_add(size=size * 40, location=(0, 0, 0))
        water = bpy.context.object; wm = bpy.data.materials.new('pv_water'); water.data.materials.append(wm)
        try: wm.use_nodes = True
        except Exception: pass
        wb = next(n for n in wm.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
        wb.inputs['Base Color'].default_value = (0.02, 0.18, 0.35, 1); wb.inputs['Alpha'].default_value = 0.55; wb.inputs['Roughness'].default_value = 0.1
    for (az, el, energy, sz) in ((40, 55, 900, 6), (-110, 35, 420, 8), (160, 60, 380, 8)):
        d = size * 1.6; a = math.radians(az); e = math.radians(el)
        bpy.ops.object.light_add(type='AREA', location=(centre.x + d * math.cos(a) * math.cos(e), centre.y + d * math.sin(a) * math.cos(e), d * math.sin(e)))
        L = bpy.context.object; L.data.energy = energy * (size / 4.5) ** 2; L.data.size = sz * size / 4.5
        L.rotation_euler = (centre - L.location).to_track_quat('-Z', 'Y').to_euler()
    cam_data = bpy.data.cameras.new('cam'); cam = bpy.data.objects.new('cam', cam_data); SCENE.collection.objects.link(cam); SCENE.camera = cam
    cam_data.lens = 70
    corners = []
    for k in ('body', 'glass'):
        if k not in OBJ: continue
        co = np.empty(len(OBJ[k].data.vertices) * 3, np.float32); OBJ[k].data.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
        corners += [Vector(v) for v in co[::max(1, len(co) // 1500)].tolist()]
    if WHEELS:
        for k in HUB_KEYS:
            r = WHEELS[hub_wheel(k)]['radius']; h0 = HUBS[k]
            corners += [Vector((float(h0[0] + dx), float(h0[1]), float(h0[2] + dz))) for dx, dz in ((r, 0), (-r, 0), (0, -r), (0, r))]
    for sp in SPINNERS.values():
        pts = np.vstack([c['pos'] for c in sp['chunks']]) + sp['hub']
        corners += [Vector(v) for v in pts[::max(1, len(pts) // 300)].tolist()]
    def fit_distance(direction, w, h, fill=0.9):
        fwd = -direction; right = fwd.cross(Vector((0, 0, 1))).normalized(); up = right.cross(fwd)
        th = 18.0 / cam_data.lens * fill; tv = th * h / w
        return max(max((c - centre).dot(direction) + abs((c - centre).dot(right)) / th,
                       (c - centre).dot(direction) + abs((c - centre).dot(up)) / tv) for c in corners)
    shots = [('preview.png', OPT.get('preview_az', 32), OPT.get('preview_el', 14), 1280, 720),
             ('preview_rear.png', 205, 28, 960, 540)]
    for fname, az, el, w, h in shots:
        a = math.radians(az); e = math.radians(el)
        direction = Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)))
        SCENE.render.resolution_x = w; SCENE.render.resolution_y = h; SCENE.render.resolution_percentage = 100
        dist = fit_distance(direction, w, h)
        cam.location = centre + direction * dist
        cam.rotation_euler = (centre - cam.location).to_track_quat('-Z', 'Y').to_euler()
        SCENE.render.filepath = os.path.join(OUT, fname)
        SCENE.render.image_settings.file_format = 'PNG'
        bpy.ops.render.render(write_still=True)
        log('rendered', fname)
        if OPT.get('probe_px'): probe_pixels(cam, cam_data, w, h, fname)
    # the traffic LOD on its own, same camera as the rear shot
    for k in ('body', 'glass'):
        if k in OBJ: OBJ[k].hide_render = True
    for ob in SCENE.objects:
        if ob.name.startswith('pv_wheel_') and 'wheel_low' in OBJ: ob.data = OBJ['wheel_low'].data
    OBJ['low'].hide_render = False
    for slot, mat in MATS.items():
        if SLOTS.get(slot, {}).get('kind') == 'glass':
            b = next((n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None)
            if b is not None: b.inputs['Alpha'].default_value = 1.0
    a = math.radians(32); e = math.radians(14)
    direction = Vector((math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)))
    cam.location = centre + direction * fit_distance(direction, 960, 540)
    cam.rotation_euler = (centre - cam.location).to_track_quat('-Z', 'Y').to_euler()
    SCENE.render.resolution_x = 960; SCENE.render.resolution_y = 540
    SCENE.render.filepath = os.path.join(OUT, 'preview_low.png')
    bpy.ops.render.render(write_still=True)
    log('rendered preview_low.png')

json.dump(man, open(os.path.join(OUT, 'manifest.json'), 'w', encoding='utf-8'), indent=1)
for k in [k for k in OBJ if k.split('_')[0] in ('left', 'right', 'steer', 'open')]:
    bpy.data.objects.remove(OBJ.pop(k), do_unlink=True)              # not in the pictures: they lie at the origin
if not OPT.get('no_preview'):
    render_previews()
log('done', ID, man['length'], man['width'], man['height'], man['triangles'])
