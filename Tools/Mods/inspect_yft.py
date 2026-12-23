"""Diagnostic: summarise a CodeWalker .yft.xml (bones, shaders, geometries, fragment children).
python inspect_yft.py <file.yft.xml>
"""
import sys, xml.etree.ElementTree as ET
import numpy as np

root = ET.parse(sys.argv[1]).getroot()
dr = root.find('Drawable')
print('NAME', root.findtext('Name'), 'bbox', dr.find('BoundingBoxMin').attrib, dr.find('BoundingBoxMax').attrib)
bones = dr.findall('Skeleton/Bones/Item')
print('BONES', len(bones))
BN = [b.findtext('Name') for b in bones]
for b in bones:
    t = b.find('Translation').attrib; r = b.find('Rotation').attrib
    print('  %3s %-22s tag=%-6s parent=%-3s T=(%s %s %s) R=(%s %s %s %s)' % (b.find('Index').get('value'), b.findtext('Name'), b.find('Tag').get('value'),
          b.find('ParentIndex').get('value'), t['x'][:7], t['y'][:7], t['z'][:7], r['x'][:6], r['y'][:6], r['z'][:6], r['w'][:6]))
shaders = dr.findall('ShaderGroup/Shaders/Item')
print('SHADERS', len(shaders))
for i, s in enumerate(shaders):
    tex = {p.get('name'): p.findtext('Name') for p in s.findall('Parameters/Item') if p.get('type') == 'Texture'}
    vec = {p.get('name'): (p.get('x'), p.get('y'), p.get('z'), p.get('w')) for p in s.findall('Parameters/Item') if p.get('type') == 'Vector' and p.get('name') in ('matDiffuseColor', 'DiffuseColor', 'emissiveMultiplier', 'matDiffuseColor2')}
    print('  %3d %-28s bucket=%s %s %s' % (i, s.findtext('Name'), s.find('RenderBucket').get('value'), tex, vec))

def models(drawable, label):
    for lod in ('High', 'Medium', 'Low', 'VeryLow'):
        for mi, m in enumerate(drawable.findall('DrawableModels%s/Item' % lod)):
            print('%s LOD=%s model %d skin=%s bone=%s mask=%s flags=%s' % (label, lod, mi, m.find('HasSkin').get('value'), m.find('BoneIndex').get('value'),
                  m.find('RenderMask').get('value'), m.find('Flags').get('value')))
            for gi, g in enumerate(m.findall('Geometries/Item')):
                layout = [c.tag for c in g.find('VertexBuffer/Layout')]
                rows = g.findtext('VertexBuffer/Data').strip().split('\n')
                idx = g.findtext('IndexBuffer/Data').split()
                width = len(rows[0].split())
                arr = np.array([r.split() for r in rows], dtype=np.float64)
                used = ''
                col = 0
                widths = {'Position': 3, 'BlendWeights': 4, 'BlendIndices': 4, 'Normal': 3, 'Colour0': 4, 'Colour1': 4, 'Tangent': 4}
                for name in layout:
                    w = widths.get(name, 2)
                    if name == 'BlendWeights': wcol = col
                    if name == 'BlendIndices':
                        best = np.argmax(arr[:, wcol:wcol + 4], axis=1)
                        bi = arr[:, col:col + 4].astype(int)[np.arange(len(arr)), best]
                        vals, counts = np.unique(bi, return_counts=True)
                        used = ' bones=' + ','.join('%s:%d' % (BN[v] if v < len(BN) else v, c) for v, c in zip(vals, counts))
                    col += w
                mn = arr[:, 0:3].min(0); mx = arr[:, 0:3].max(0)
                print('   g%-3d sh=%-3s v=%-6d t=%-6d w=%d(%d) min=(%.2f %.2f %.2f) max=(%.2f %.2f %.2f) %s%s' % (gi, g.find('ShaderIndex').get('value'), len(rows), len(idx) // 3,
                      width, col, mn[0], mn[1], mn[2], mx[0], mx[1], mx[2], ''.join(x[0]+x[-1] for x in layout) if '-q' in sys.argv else '/'.join(layout), used))
models(dr, 'MAIN')
lod = root.find('Physics/LOD1')
if lod is not None:
    groups = [g.findtext('Name') for g in lod.findall('Groups/Item')]
    print('GROUPS', groups)
    for ci, c in enumerate(lod.findall('Children/Item')):
        gi = int(c.find('GroupIndex').get('value'))
        d = c.find('Drawable')
        has = d is not None and d.find('DrawableModelsHigh') is not None
        print('CHILD %d group=%s tag=%s drawable=%s' % (ci, groups[gi] if gi < len(groups) else gi, c.find('BoneTag').get('value'), has))
        if has:
            cs = d.findall('ShaderGroup/Shaders/Item')
            for i, s in enumerate(cs):
                tex = {p.get('name'): p.findtext('Name') for p in s.findall('Parameters/Item') if p.get('type') == 'Texture'}
                print('     childshader %d %s %s' % (i, s.findtext('Name'), tex))
            models(d, '   CHILD%d' % ci)
