"""Convert a Serious Sam TFE level into our renderer's level format.

    py -3 convert.py <data folder> <level.wld> <out base name> [--lm-scale N]

Writes <out>.lvl: the platform-neutral level (RGBA textures, RGB lightmap
pages, batched triangles). Platform packers (pack_dc.py, ...) turn it into
what each console wants.

Lighting is baked here the way Serious Engine 1 mixes its shadow layers
(Light/LayerMixer.cpp): sector ambient, plus each light's layer, masked by
the precalculated shadow bits saved in the level. Lightmap value 128 = 1.0,
the engine's 2x modulate.
"""
import math
import os
import struct
import sys
import zipfile
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sewld
import semdl
import setex

BPOF_TRANSPARENT = 1 << 5
BPOF_FULLBRIGHT = 1 << 14
BPOF_TRANSLUCENT = 1 << 15
BPOF_HASDIRLIGHT = 1 << 16
BPOF_INVISIBLE = 1 << 17
BPOF_NOPLANEDIFF = 1 << 20
BPOF_PORTAL = 1 << 22
BPOF_HASDIRAMBIENT = 1 << 24
BPOF_DYNONLY = 1 << 26
BSLF_CALCULATED, BSLF_ALLDARK, BSLF_ALLLIGHT = 1, 4, 8
ENF_BACKGROUND = 1 << 9

# batch blend modes in the output
BLEND_OPAQUE, BLEND_ALPHATEST, BLEND_BLEND, BLEND_ADD = 0, 1, 2, 3
# batch flags (also read by the viewers)
FL_D1_STORM, FL_D2_STORM, FL_LM_STORM, FL_LM_ADD, FL_D1_FADE, FL_STORM_ALPHA = 1, 2, 4, 8, 16, 32
FL_TWOSIDED = 64      # seen from both sides: never back-face culled
FL_FLIPBOOK = 128     # texture holds FIRE_FRAMES frames side by side
FL_UNLIT = 256        # model part drawn at full brightness (additive effects)
FL_D1_ADD, FL_D2_ADD = 512, 1024   # layer 1/2 is added (texture blending 3 "Add")
FIRE_FRAMES = 4
BPOF_DOUBLESIDED = 1 << 3
BPOF_PASSABLE = 1 << 11
BPOF_DETAILPOLYGON = 1 << 21

MAX_TEX = 256       # largest texture side after conversion
MODEL_NEAR_POLYS = 400  # polygon budget of a model's near detail
MODEL_FAR_POLYS = 120   # and of its far detail
MODEL_TINY_POLYS = 40   # and when it is only a few pixels big
MAX_ANIM_FRAMES = 32    # longest animation kept for the console
PAGE = 512          # lightmap atlas page size


# ------------------------------------------------------------ data access

class Data:
    def __init__(self, root):
        self.root = root
        self.zips = []
        for f in sorted(os.listdir(root)):
            if f.lower().endswith('.gro'):
                z = zipfile.ZipFile(os.path.join(root, f))
                names = {i.filename.lower().replace('/', '\\'): i.filename for i in z.infolist()}
                self.zips.append((z, names))
        self.tex_cache = {}

    def read(self, name):
        p = os.path.join(self.root, name.replace('\\', os.sep))
        if name and os.path.isfile(p):
            return open(p, 'rb').read()
        key = name.lower().replace('/', '\\')
        for z, names in reversed(self.zips):   # later archives override
            if key in names:
                return z.read(names[key])
        return None

    def texture(self, name):
        key = name.lower()
        if key not in self.tex_cache:
            data = self.read(name)
            tex = None
            if data:
                try:
                    tex = setex.read_tex(data, self.texture)
                except Exception as ex:
                    print('texture %s: %s' % (name, ex))
            self.tex_cache[key] = tex
        return self.tex_cache[key]


# ------------------------------------------------------------ images

def resize_box(rgba, w, h, max_side):
    while w > max_side or h > max_side:
        nw, nh = max(w // 2, 1), max(h // 2, 1)
        out = bytearray(nw * nh * 4)
        sx = 2 if w > 1 else 1
        sy = 2 if h > 1 else 1
        for y in range(nh):
            r0 = (y * sy) * w * 4
            r1 = (y * sy + sy - 1) * w * 4
            for x in range(nw):
                a = r0 + x * sx * 4
                b = a + (sx - 1) * 4
                c = r1 + x * sx * 4
                d = c + (sx - 1) * 4
                o = (y * nw + x) * 4
                for k in range(4):
                    out[o + k] = (rgba[a + k] + rgba[b + k] + rgba[c + k] + rgba[d + k] + 2) >> 2
        rgba, w, h = bytes(out), nw, nh
    return rgba, w, h


def write_png(path, w, h, data, channels):
    raw = b''.join(b'\x00' + data[y * w * channels:(y + 1) * w * channels] for y in range(h))
    def chunk(t, d):
        c = struct.pack('>I', len(d)) + t + d
        return c + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    ct = {3: 2, 4: 6}[channels]
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, ct, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b'')
    open(path, 'wb').write(png)


# ------------------------------------------------------------ lighting

def col_rgb(c):
    return ((c >> 24) & 255, (c >> 16) & 255, (c >> 8) & 255)


class Light:
    def __init__(self, ent):
        pr = {k & 0xff: v[1] for k, v in ent['props'].items()}
        self.pos = ent['placement'][:3]
        self.angles = ent['placement'][3:]
        self.color = col_rgb(pr.get(2, 0x7f7f7f00))
        self.ambient = col_rgb(pr.get(9, 0))
        self.falloff = max(pr.get(1, 8.0), 0.01)
        self.hotspot = pr.get(4, 0.0)
        typ = pr.get(8, 0)
        self.directional = typ == 3
        self.dark = bool(pr.get(12, 0)) and not self.directional
        self.sub_ambient = bool(pr.get(15, 0))
        self.dynamic = bool(pr.get(26, 0))
        self.diffusion = bool(pr.get(27, 1)) and typ not in (1, 2) and not self.dynamic
        if typ in (2, 4):
            self.hotspot = self.falloff * 0.9
        if not self.directional:
            self.ambient = (0, 0, 0)
        m = sewld.rotation_matrix(*self.angles)
        self.direction = sewld.mat_vec(m, (0.0, 0.0, -1.0))


def bake_polygon(po, sector, ent_rot, ent_pos, layer_lights, scale):
    """Returns (w, h, rgb bytes, mex->pixel transform) for one polygon."""
    sm = po['shadow']
    mip = sm['first_mip']
    full_u = sm['poly_u'] or (sm['width'] >> mip)
    full_v = sm['poly_v'] or (sm['height'] >> mip)
    full_u = max(min(full_u, sm['width'] >> mip), 1)
    full_v = max(min(full_v, sm['height'] >> mip), 1)
    w = max((full_u + scale - 1) // scale, 1)
    h = max((full_v + scale - 1) // scale, 1)
    step = (1 << mip) * scale              # mex per output texel
    plane = sector['planes'][po['plane']]
    mv = sewld.default_mapping(plane)
    o, ua, va = mv
    # world-space origin and steps of the output texel grid (texel centres)
    def world(s_m, t_m):
        p = (o[0] + ua[0] * s_m + va[0] * t_m, o[1] + ua[1] * s_m + va[1] * t_m,
             o[2] + ua[2] * s_m + va[2] * t_m)
        p = sewld.mat_vec(ent_rot, p)
        return (p[0] + ent_pos[0], p[1] + ent_pos[1], p[2] + ent_pos[2])
    s0 = (-sm['off_x'] + step * 0.5) / 1024.0
    t0 = (-sm['off_y'] + step * 0.5) / 1024.0
    p00 = world(s0, t0)
    pu = world(s0 + step / 1024.0, t0)
    pv = world(s0, t0 + step / 1024.0)
    du = (pu[0] - p00[0], pu[1] - p00[1], pu[2] - p00[2])
    dv = (pv[0] - p00[0], pv[1] - p00[1], pv[2] - p00[2])
    n_abs = sewld.normalize(sewld.mat_vec(ent_rot, plane[:3]))
    d_abs = sewld.dot(n_abs, p00)

    flags = po['flags']
    amb = list(col_rgb(sector['ambient']))
    if flags & BPOF_DYNONLY:
        amb = [128, 128, 128]
    layers = []
    for li, layer in enumerate(sm['layers']):
        light = layer_lights.get(li)
        if light is None or light.dynamic:
            continue
        if light.directional and (flags & BPOF_HASDIRAMBIENT):
            amb = [min(a + b, 255) for a, b in zip(amb, light.ambient)]
        if layer['mask'] is None:
            if (layer['flags'] & BSLF_CALCULATED) and not (layer['flags'] & BSLF_ALLLIGHT):
                continue
        layers.append((layer, light))
    buf = [list(amb) for _ in range(w * h)]
    if flags & BPOF_FULLBRIGHT:
        return w, h, bytes([128] * (w * h * 3)), mip, step
    for layer, light in layers:
        col = list(light.color)
        if light.sub_ambient:
            col = [max(c - a, 0) for c, a in zip(col, col_rgb(sector['ambient']))]
        mask = layer['mask']
        minu, minv, su, sv = layer['rect']
        if light.directional:
            if not (flags & BPOF_HASDIRLIGHT):
                continue
            inten = 1.0
            if not (flags & BPOF_NOPLANEDIFF):
                inten = max(-sewld.dot(n_abs, light.direction), 0.0)
            c = [x * inten for x in col]
            for y in range(h):
                for x in range(w):
                    if mask is not None:
                        fu, fv = x * scale + scale // 2, y * scale + scale // 2
                        lu, lv = fu - minu, fv - minv
                        if lu < 0 or lv < 0 or lu >= su or lv >= sv:
                            continue
                        bit = lv * su + lu
                        if not (mask[bit >> 3] >> (bit & 7)) & 1:
                            continue
                    t = buf[y * w + x]
                    t[0] += c[0]; t[1] += c[1]; t[2] += c[2]
            continue
        lp = light.pos
        f = light.falloff
        hot = min(light.hotspot, f * 0.999)
        plane_dist = abs(sewld.dot(n_abs, lp) - d_abs)
        diffuse = light.diffusion and not (flags & BPOF_NOPLANEDIFF)
        sign = -1.0 if light.dark else 1.0
        for y in range(h):
            fv = y * scale + scale // 2
            for x in range(w):
                fu = x * scale + scale // 2
                if mask is not None:
                    lu, lv = fu - minu, fv - minv
                    if lu < 0 or lv < 0 or lu >= su or lv >= sv:
                        continue
                    bit = lv * su + lu
                    if not (mask[bit >> 3] >> (bit & 7)) & 1:
                        continue
                px = p00[0] + du[0] * x + dv[0] * y - lp[0]
                py = p00[1] + du[1] * x + dv[1] * y - lp[1]
                pz = p00[2] + du[2] * x + dv[2] * y - lp[2]
                dist = math.sqrt(px * px + py * py + pz * pz)
                if dist >= f:
                    continue
                if dist <= hot:
                    k = 1.0
                else:
                    k = (f - dist) / (f - hot)
                if diffuse and dist > 0.001:
                    k *= min(plane_dist / dist * 1.0, 1.0) ** 0.5 if False else min(plane_dist / dist + 0.0, 1.0)
                k *= sign
                t = buf[y * w + x]
                t[0] += col[0] * k; t[1] += col[1] * k; t[2] += col[2] * k
    out = bytearray(w * h * 3)
    for i, t in enumerate(buf):
        out[i * 3] = min(max(int(t[0]), 0), 255)
        out[i * 3 + 1] = min(max(int(t[1]), 0), 255)
        out[i * 3 + 2] = min(max(int(t[2]), 0), 255)
    return w, h, bytes(out), mip, step


def synth_fire(raw):
    """Stand-in for the engine's procedural fire effect textures: a flame
    flipbook of FIRE_FRAMES frames side by side (drawn additively, so black
    is transparent). The renderers step through the frames."""
    if not raw or raw[8:12] != b'TDAT':
        return None
    mex_w, mex_h = struct.unpack_from('<ii', raw, 16)
    fw, h = 64, 128
    w = fw * FIRE_FRAMES
    out = bytearray(w * h * 4)
    for f in range(FIRE_FRAMES):
        ph = f * 2.0 * math.pi / FIRE_FRAMES
        for y in range(h):
            up = 1.0 - y / (h - 1.0)            # 0 at the bottom, 1 at the top
            # the tip sways and the flame breathes from frame to frame
            sway = 0.10 * up ** 1.5 * math.sin(ph + up * 5.0)
            tall = 1.0 + 0.12 * math.sin(ph * 2.0 + 1.3)
            u2 = min(up / tall, 1.0)
            width = 0.85 * (1.0 - u2) ** 0.7 + 0.04
            for x in range(fw):
                ax = abs((x + 0.5) / fw * 2.0 - 1.0 - sway)
                k = max(0.0, 1.0 - (ax / width) ** 2) ** 1.5 * (1.0 - u2) ** 0.6
                # tongues: brighter streaks that move with the frame
                k *= 0.85 + 0.15 * math.sin(x * 0.35 + up * 9.0 - ph * 3.0)
                o = (y * w + f * fw + x) * 4
                out[o] = min(255, int(255 * min(1.0, k * 1.6)))
                out[o + 1] = min(255, int(220 * k ** 1.4))
                out[o + 2] = min(255, int(120 * k ** 3))
                out[o + 3] = 255
    return dict(w=w, h=h, rgba=bytes(out), alpha=False, frames=FIRE_FRAMES, mex_w=mex_w, mex_h=mex_h)


# ------------------------------------------------------------ models
def floor_light(floors, p):
    """Lightmap colour (128 = 1.0) of the highest floor polygon under p,
    which is how the engine shades a model from the polygon below it."""
    best, best_y = None, -1e30
    for po, verts, rot, pos, mv, sm, step, lw, lh, rgb in floors:
        el = po['elements']
        tv = po['tri_vertices']
        wv = []
        for vi in tv:
            q = sewld.mat_vec(rot, verts[vi])
            wv.append((q[0] + pos[0], q[1] + pos[1], q[2] + pos[2]))
        for k in range(0, len(el) - 2, 3):
            a, b, c = wv[el[k]], wv[el[k + 1]], wv[el[k + 2]]
            d = (b[0] - a[0]) * (c[2] - a[2]) - (c[0] - a[0]) * (b[2] - a[2])
            if abs(d) < 1e-9:
                continue
            l1 = ((b[0] - p[0]) * (c[2] - p[2]) - (c[0] - p[0]) * (b[2] - p[2])) / d
            l2 = ((c[0] - p[0]) * (a[2] - p[2]) - (a[0] - p[0]) * (c[2] - p[2])) / d
            l3 = 1.0 - l1 - l2
            if min(l1, l2, l3) < -1e-4:
                continue
            y = l1 * a[1] + l2 * b[1] + l3 * c[1]
            if y > p[1] + 0.5 or y <= best_y:
                continue
            best_y = y
            best = (po, rot, pos, mv, sm, step, lw, lh, rgb, (p[0], y, p[2]))
    if best is None:
        return (128, 128, 128)
    po, rot, pos, mv, sm, step, lw, lh, rgb, hit = best
    # back to brush space, then to the lightmap texel
    d = (hit[0] - pos[0], hit[1] - pos[1], hit[2] - pos[2])
    loc = (rot[0][0] * d[0] + rot[1][0] * d[1] + rot[2][0] * d[2],
           rot[0][1] * d[0] + rot[1][1] * d[1] + rot[2][1] * d[2],
           rot[0][2] * d[0] + rot[1][2] * d[1] + rot[2][2] * d[2])
    o = mv[0]
    s = sewld.dot(mv[1], (loc[0] - o[0], loc[1] - o[1], loc[2] - o[2]))
    t = sewld.dot(mv[2], (loc[0] - o[0], loc[1] - o[1], loc[2] - o[2]))
    x = min(max(int((s * 1024.0 + sm['off_x']) / step), 0), lw - 1)
    y = min(max(int((t * 1024.0 + sm['off_y']) / step), 0), lh - 1)
    i = (y * lw + x) * 3
    return (rgb[i], rgb[i + 1], rgb[i + 2])


MODEL_BLEND = {semdl.STT_OPAQUE: BLEND_OPAQUE, semdl.STT_TRANSPARENT: BLEND_ALPHATEST,
               semdl.STT_TRANSLUCENT: BLEND_BLEND, semdl.STT_ALPHAGOURAUD: BLEND_BLEND,
               semdl.STT_ADD: BLEND_ADD, semdl.STT_MULTIPLY: BLEND_BLEND}


LAYER_PROP_NEAR, LAYER_PROP_FAR = 2, 3


def build_mesh(mdl, tex, tid, mip_index, anim=None, aset=None):
    """One model mip in model space: parts by blending, each vertex with
    position, UV and normal. Instances place, light and draw it."""
    mip = mdl['mips'][min(mip_index, len(mdl['mips']) - 1)]
    P = mdl['positions']
    # vertex normals from the faces (frame normals need the engine's tables)
    normals = [[0.0, 0.0, 0.0] for _ in P]
    for po in mip['polygons']:
        vs = [P[a] for a, _ in po['verts']]
        for k in range(1, len(vs) - 1):
            a, b, c = vs[0], vs[k], vs[k + 1]
            n = sewld.cross((b[0] - a[0], b[1] - a[1], b[2] - a[2]), (c[0] - a[0], c[1] - a[1], c[2] - a[2]))
            for fi, _ in (po['verts'][0], po['verts'][k], po['verts'][k + 1]):
                normals[fi][0] += n[0]; normals[fi][1] += n[1]; normals[fi][2] += n[2]
    frames = tex.get('frames', 1)
    parts = {}
    for po in mip['polygons']:
        if po['surface'] >= len(mip['surfaces']):
            continue
        surf = mip['surfaces'][po['surface']]
        if surf['flags'] & semdl.SRF_INVISIBLE:
            continue
        blend = MODEL_BLEND.get(surf['translucency'], BLEND_OPAQUE)
        if blend == BLEND_OPAQUE and tex['alpha']:
            blend = BLEND_ALPHATEST
        flags = FL_FLIPBOOK if frames > 1 else 0
        if blend == BLEND_ADD:
            flags |= FL_UNLIT
        part = parts.setdefault((blend, flags), [[], []])
        vbase = len(part[0])
        for fi, ti in po['verts']:
            uv = mip['tverts'][ti] if ti < len(mip['tverts']) else (0, 0)
            n = sewld.normalize(normals[fi]) if any(normals[fi]) else (0.0, 1.0, 0.0)
            part[0].append((P[fi][0], P[fi][1], P[fi][2],
                            uv[0] / tex['mex_w'] / frames, uv[1] / tex['mex_h'], n[0], n[1], n[2], fi))
        for k in range(1, len(po['verts']) - 1):
            part[1].append((vbase, vbase + k, vbase + k + 1))
    radius = max((math.sqrt(sum(x * x for x in p)) for p in P), default=0.0)
    if anim:
        radius = max([radius] + [math.sqrt(sum(x * x for x in p)) for fr in anim['positions'] for p in fr])
    return dict(tex=tid, radius=radius, aset=aset,
                parts=[dict(blend=b, flags=f, verts=v, tris=tr) for (b, f), (v, tr) in parts.items() if tr])


# ------------------------------------------------------------ atlas

class Atlas:
    def __init__(self):
        self.pages = []

    def _new_page(self):
        self.pages.append(dict(data=bytearray(PAGE * PAGE * 3), x=0, y=0, row=0))

    def add(self, w, h, rgb):
        pw, ph = w + 2, h + 2          # one texel border, copied from the edge
        if pw > PAGE or ph > PAGE:
            raise ValueError('lightmap too big')
        if not self.pages:
            self._new_page()
        pg = self.pages[-1]
        if pg['x'] + pw > PAGE:
            pg['x'] = 0
            pg['y'] += pg['row']
            pg['row'] = 0
        if pg['y'] + ph > PAGE:
            self._new_page()
            pg = self.pages[-1]
        x0, y0 = pg['x'], pg['y']
        d = pg['data']
        for yy in range(ph):
            sy = min(max(yy - 1, 0), h - 1)
            for xx in range(pw):
                sx = min(max(xx - 1, 0), w - 1)
                s = (sy * w + sx) * 3
                o = ((y0 + yy) * PAGE + x0 + xx) * 3
                d[o:o + 3] = rgb[s:s + 3]
        pg['x'] += pw
        pg['row'] = max(pg['row'], ph)
        return len(self.pages) - 1, x0 + 1, y0 + 1


# ------------------------------------------------------------ conversion

def convert(data_root, wld_name, out_base, lm_scale=1):
    data = Data(data_root)
    world = sewld.read_world(data.read(wld_name), wld_name)
    ents = world['entities']
    by_id = {e.get('file_id'): e for e in ents} if world['entities_by_id'] else None

    # which light owns each shadow layer
    layer_owner = {}
    for e in ents:
        if e.get('light_layers'):
            light = Light(e)
            for b, m, s, p, l in e['light_layers']:
                layer_owner[(b, m, s, p, l)] = light

    textures = []           # list of dicts
    tex_index = {}

    def tex_id(name):
        if not name:
            return -1
        if name.lower() in tex_index:
            return tex_index[name.lower()]
        t = data.texture(name)
        if t is None and 'fire' in name.lower():
            t = synth_fire(data.read(name))
        if t is None:
            tex_index[name.lower()] = -1
            return -1
        rgba, w, h = resize_box(t['rgba'], t['w'], t['h'], MAX_TEX)
        tex_index[name.lower()] = len(textures)
        textures.append(dict(name=name, w=w, h=h, rgba=rgba, alpha=t['alpha'], frames=t.get('frames', 1),
                             mex_w=t['mex_w'], mex_h=t['mex_h']))
        return tex_index[name.lower()]

    atlas = Atlas()
    lightmaps = []
    floors = []
    batches = {}            # (layer, tex, page, blend) -> [verts, indices]
    # the engine sector of every batch triangle (<out>.sec): sectors are
    # numbered over brush entities in file order, then their first mip's
    # sectors, as the Serious Engine port numbers them for hosted mode
    tri_sector = {}         # batch key -> sector number per triangle
    sector_polys = []       # polygon count per sector number
    stats = dict(polys=0, tris=0, skipped=0)
    start = None
    markers = []
    bg_viewer = None
    if world['background_viewer'] != -1:
        bg_viewer = by_id.get(world['background_viewer']) if by_id else ents[world['background_viewer']]

    walls = []
    # moving brushes (doors, lifts): drawn and collided at their own place,
    # so their polygons stay in brush space in batches of their own
    movers, mover_of = [], {}
    for ent in ents:
        if ent['class'].lower().endswith('movingbrush.ecl') and ent.get('render') == 4 and 'brush' in ent:
            mover_of[id(ent)] = len(movers)
            movers.append(dict(ent=ent, walls=[]))
    for ent in ents:
        cls = ent['class'].lower()
        if 'playermarker' in cls:
            markers.append(ent['placement'])
        if ent.get('render') != 4 or 'brush' not in ent:
            continue
        background = bool(ent['flags'] & ENF_BACKGROUND)
        mi = mover_of.get(id(ent))
        ibr = ent['brush']
        brush = world['brushes'][ibr]
        rot = sewld.rotation_matrix(*ent['placement'][3:])
        pos = ent['placement'][:3]
        mip = brush['mips'][0]
        for isec, sector in enumerate(mip['sectors']):
            gsec = len(sector_polys)
            sector_polys.append(len(sector['polygons']))
            if sector['flags'] & (1 << 5):          # BSCF_INVISIBLE
                pass
            verts = sector['vertices']
            for ipo, po in enumerate(sector['polygons']):
                fl = po['flags']
                # every physical barrier, seen or not, bounds where the
                # player can go (used for the visibility sets)
                if not background and not (fl & BPOF_PASSABLE):
                    tv, el = po['tri_vertices'], po['elements']
                    wv = []
                    for vi in tv:
                        if mi is not None:
                            wv.append(tuple(verts[vi]))
                            continue
                        pw = sewld.mat_vec(rot, verts[vi])
                        wv.append((pw[0] + pos[0], pw[1] + pos[1], pw[2] + pos[2]))
                    for i in range(0, len(el) - 2, 3):
                        (movers[mi]['walls'] if mi is not None else walls).append(wv[el[i]] + wv[el[i + 1]] + wv[el[i + 2]])
                if fl & BPOF_INVISIBLE:
                    stats['skipped'] += 1
                    continue
                if (fl & BPOF_PORTAL) and not (fl & (BPOF_TRANSLUCENT | BPOF_TRANSPARENT)):
                    stats['skipped'] += 1
                    continue
                t0 = po['tex'][0]
                tid = tex_id(t0['name'])
                if tid < 0:
                    stats['skipped'] += 1
                    continue
                tex = textures[tid]
                blend = BLEND_OPAQUE
                if fl & BPOF_TRANSPARENT:
                    blend = BLEND_ALPHATEST
                if fl & BPOF_TRANSLUCENT or t0['blend'] == 2:
                    blend = BLEND_BLEND if t0['blend'] != 3 else BLEND_ADD
                if t0['blend'] == 3:
                    blend = BLEND_ADD
                # lightmap: full-bright polygons have none in the engine, so
                # the shadow blending ("Stormy sky shade" on the canyon
                # cliffs) never darkens them; only their shade layers do
                page, lx, ly = -1, 0, 0
                lm_index = -1
                if not background and not (fl & BPOF_FULLBRIGHT):
                    layer_lights = {}
                    for li in range(len(po['shadow']['layers'])):
                        lt = layer_owner.get((ibr, 1, isec, ipo, li))
                        if lt:
                            layer_lights[li] = lt
                    sc = lm_scale
                    while True:
                        lw, lh, rgb, smip, step = bake_polygon(po, sector, rot, pos, layer_lights, sc)
                        if lw + 2 <= PAGE and lh + 2 <= PAGE:
                            break
                        sc *= 2
                    lm_index = len(lightmaps)
                    lightmaps.append((lw, lh, rgb))
                    page = 0
                plane = sector['planes'][po['plane']]
                mv = sewld.default_mapping(plane)
                sm = po['shadow']
                if page >= 0 and not background:
                    n_w = sewld.mat_vec(rot, plane[:3])
                    if n_w[1] > 0.6:
                        floors.append((po, verts, rot, pos, mv, sm, step, lw, lh, rgb))
                tcol = t0['color']
                # shade layers (texture blendings 1 "Shade", 4 "Shade
                # pulsating", 9 "Stormy sky shade"): 2x modulate passes;
                # 3 "Add": added on top (a space sky's Earth and nebulae)
                details = []
                for li in (1, 2):
                    tx = po['tex'][li]
                    ok = tx['blend'] in (1, 3, 4, 9) or (li == 1 and tx['blend'] == 8)
                    did = tex_id(tx['name']) if tx['name'] and ok else -1
                    details.append((did, tx))
                # clamped mapping (BPTF_CLAMPU/V): the panorama frames
                for did, tx in [(tid, t0)] + details:
                    if did >= 0 and tx['flags'] & 3:
                        textures[did]['clamp'] = textures[did].get('clamp', 0) | (tx['flags'] & 3)
                dflags = 0
                # bit 0/1: shade layer 1/2 uses "Stormy sky shade": drawn at
                # every distance (the cliffs' rock layer) and darkened by the
                # storm; other shade layers are near-only detail
                if details[0][0] >= 0 and details[0][1]['blend'] == 9:
                    dflags |= FL_D1_STORM
                if details[1][0] >= 0 and details[1][1]['blend'] == 9:
                    dflags |= FL_D2_STORM
                # bit 4: layer 1 is the stormy version of the base texture,
                # faded in by the storm ("Stormy sky blend")
                if details[0][0] >= 0 and details[0][1]['blend'] == 8:
                    dflags |= FL_D1_FADE
                if details[0][0] >= 0 and details[0][1]['blend'] == 3:
                    dflags |= FL_D1_ADD
                if details[1][0] >= 0 and details[1][1]['blend'] == 3:
                    dflags |= FL_D2_ADD
                # bit 2/3: lightmap darkened by the storm / added, not multiplied
                if po['shadow_blend'] == 9 and not (fl & BPOF_FULLBRIGHT):
                    dflags |= FL_LM_STORM
                elif po['shadow_blend'] == 3:
                    dflags |= FL_LM_ADD
                # bit 5: translucent polygon that only shows in the storm
                if blend >= BLEND_BLEND and t0['blend'] == 8:
                    dflags |= FL_STORM_ALPHA
                # the engine shows a polygon only from the front of its
                # plane, except double-sided detail polygons
                if (fl & BPOF_DOUBLESIDED) and (fl & BPOF_DETAILPOLYGON):
                    dflags |= FL_TWOSIDED
                layer = 16 + mi if mi is not None else (1 if background else 0)
                key = (layer, tid, page, blend, details[0][0], details[1][0], dflags)
                b = batches.setdefault(key, [[], []])
                bsec = tri_sector.setdefault(key, [])
                vbase = len(b[0])
                for vi in po['tri_vertices']:
                    pr = verts[vi]
                    pw = sewld.mat_vec(rot, pr)
                    pw = (pw[0] + pos[0], pw[1] + pos[1], pw[2] + pos[2])
                    if mi is not None:
                        pw = tuple(pr)          # brush space
                    um, vm = sewld.texture_coords(mv, t0['mapping'], pr)
                    u = um * 1024.0 / tex['mex_w']
                    v = vm * 1024.0 / tex['mex_h']
                    if page >= 0:
                        s = sewld.dot(mv[1], (pr[0] - mv[0][0], pr[1] - mv[0][1], pr[2] - mv[0][2]))
                        t = sewld.dot(mv[2], (pr[0] - mv[0][0], pr[1] - mv[0][1], pr[2] - mv[0][2]))
                        px = (s * 1024.0 + sm['off_x']) / step
                        py = (t * 1024.0 + sm['off_y']) / step
                        lu, lv = px, py
                    else:
                        lu = lv = 0.0
                    duv = []
                    for did, tx in details:
                        if did < 0:
                            duv += [0.0, 0.0]
                            continue
                        dm, dn = sewld.texture_coords(mv, tx['mapping'], pr)
                        duv += [dm * 1024.0 / textures[did]['mex_w'], dn * 1024.0 / textures[did]['mex_h']]
                    b[0].append([pw[0], pw[1], pw[2], u, v, lu, lv, tcol, lm_index if page >= 0 else -1] + duv)
                el = po['elements']
                n_w = sewld.mat_vec(rot, plane[:3]) if mi is None else plane[:3]
                for k in range(0, len(el) - 2, 3):
                    tri = [vbase + el[k], vbase + el[k + 1], vbase + el[k + 2]]
                    # wind every triangle so its geometric normal is the
                    # plane's front (the packer culls back faces from it)
                    pa, pb, pc = (b[0][i][:3] for i in tri)
                    e1 = (pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2])
                    e2 = (pc[0] - pa[0], pc[1] - pa[1], pc[2] - pa[2])
                    cr = (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0])
                    if sewld.dot(cr, n_w) < 0:
                        tri[1], tri[2] = tri[2], tri[1]
                    b[1].append(tuple(tri))
                    bsec.append(gsec)
                stats['polys'] += 1
                stats['tris'] += len(el) // 3

    # ---- models (static props), lit from the floor below them
    sun = None
    for e in ents:
        if e.get('light_layers') or 'light.ecl' in e['class'].lower():
            lt = Light(e)
            if lt.directional and max(lt.color) > 0:
                sun = lt
                break
    model_cache = {}
    nmodels = 0
    meshes, mesh_index, instances = [], {}, []
    anim_cache = {}
    seen_instances = set()

    def load_model(name, frame):
        key = (name.lower(), frame)
        if key not in model_cache:
            try:
                model_cache[key] = semdl.read_mdl(data.read(name), frame)
            except Exception as ex:
                print('model %s: %s' % (name, ex))
                model_cache[key] = None
        return model_cache[key]

    animsets, animset_index = [], {}
    ROLE_NAMES = (None, ('WALK', 'WALKLOOP', 'WALKBIG'), ('RUN', 'RUNLOOP', 'WALK'),
                  ('ATTACK', 'FIRE', 'MELEE', 'HIT', 'BITE', 'PUNCH'), ('DEATH', 'DIE'))
    ROLE_CAP = (8, 14, 12, 12, 10)

    def animset(name, base, ai):
        """Frames of the idle (placed) animation and of walk, run, attack
        and death, with each frame's vertex normals."""
        key = (name.lower(), ai)
        if key in animset_index:
            return animset_index[key]
        anims = base['anims']
        names = [a[0].upper() for a in anims]
        roles = []
        for r, pats in enumerate(ROLE_NAMES):
            if r == 0:
                idx = ai if 0 <= ai < len(anims) else 0
            else:
                idx = next((i for p in pats for i, n in enumerate(names) if n == p), None)
                if idx is None:
                    idx = next((i for p in pats for i, n in enumerate(names) if n.startswith(p)), None)
                if idx is None:
                    idx = roles[0][0] if r != 2 else roles[1][0]
            roles.append((idx,))
        frames, table = [], []
        for r, (idx,) in enumerate(roles):
            fl = list(anims[idx][2]) if idx < len(anims) else [0]
            secs = anims[idx][1] if idx < len(anims) else 0.1
            cap = ROLE_CAP[r]
            if len(fl) > cap:          # keep the timing: longer frames
                step = len(fl) / cap
                secs *= step
                fl = [fl[int(i * step)] for i in range(cap)]
            table.append((len(frames), len(fl), secs, 0 if r == 4 or r == 3 and False else 1))
            frames += [min(f, base['frames'] - 1) for f in fl]
        if len(frames) <= 1:
            animset_index[key] = None
            return None
        full = semdl.read_mdl(data.read(name), 0, frames)
        normals = []
        for fr in full['frame_positions']:
            acc = [[0.0, 0.0, 0.0] for _ in fr]
            for po in base['mips'][0]['polygons']:
                vs = [fr[a] for a, _ in po['verts']]
                for k in range(1, len(vs) - 1):
                    a0, b0, c0 = vs[0], vs[k], vs[k + 1]
                    n = sewld.cross((b0[0] - a0[0], b0[1] - a0[1], b0[2] - a0[2]),
                                    (c0[0] - a0[0], c0[1] - a0[1], c0[2] - a0[2]))
                    for fi2, _ in (po['verts'][0], po['verts'][k], po['verts'][k + 1]):
                        acc[fi2][0] += n[0]; acc[fi2][1] += n[1]; acc[fi2][2] += n[2]
            normals.append([sewld.normalize(n) if any(n) else (0.0, 1.0, 0.0) for n in acc])
        animset_index[key] = len(animsets)
        animsets.append(dict(positions=full['frame_positions'], normals=normals, roles=table,
                             names=[anims[i][0] if i < len(anims) else '' for (i,) in roles]))
        return animset_index[key]

    def mat_mul(a, b):
        return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]

    def place(mo, rot, pos, light, depth=0, link=None, prefab=False):
        """Add one model object and, recursively, its attachments, posed in
        the first frame of its current animation (as the engine shows a
        model whose animation has not advanced)."""
        nonlocal nmodels
        name = mo.get('model') or ''
        if not name or depth > 4:
            return
        base = load_model(name, 0)
        if base is None:
            return
        frame = 0
        ai = (mo.get('anim') or {}).get('anim', 0)
        if 0 <= ai < len(base['anims']) and base['anims'][ai][2]:
            frame = min(base['anims'][ai][2][0], base['frames'] - 1)
        mdl = load_model(name, frame) if frame else base
        # enemies carry their animations (idle, walk, run, attack, death)
        aset = animset(name, base, ai) if 'enemies' in name.lower() else None
        st = mo.get('stretch', (1.0, 1.0, 1.0))
        tid = tex_id((mo.get('textures') or [''])[0])
        if tid >= 0 and mdl['mips']:
            # near and far detail: the first model mips within the polygon
            # budgets (the engine also switches mips by distance)
            counts = [len(mp['polygons']) for mp in mdl['mips']]
            last = len(counts) - 1
            near = next((i for i, n in enumerate(counts) if n <= MODEL_NEAR_POLYS), last)
            far = next((i for i, n in enumerate(counts) if i >= near and n <= MODEL_FAR_POLYS), last)
            tiny = next((i for i, n in enumerate(counts) if i >= far and n <= MODEL_TINY_POLYS), last)
            ids = []
            for mi in (near, far, tiny):
                key = (name.lower(), frame, mi, tid, aset if aset is not None else -1)
                if key not in mesh_index:
                    mesh_index[key] = len(meshes)
                    meshes.append(build_mesh(mdl, textures[tid], tid, mi, animsets[aset] if aset is not None else None, aset))
                ids.append(mesh_index[key])
            # matrix: rotation times the object's stretch
            m = [[rot[i][j] * st[j] for j in range(3)] for i in range(3)]
            ikey = (ids[0], tuple(round(x, 1) for x in pos))
            if ikey in seen_instances and not prefab:
                return
            seen_instances.add(ikey)
            my_index = len(instances)
            instances.append(dict(near=ids[0], far=ids[1], tiny=ids[2], m=m, pos=tuple(pos), light=tuple(light),
                                  radius=meshes[ids[0]]['radius'] * max(abs(x) for x in st),
                                  link=dict(link, cst=tuple(st)) if link else None, hidden=prefab))
            nmodels += 1
        else:
            my_index = -1
        P = [(v[0] * st[0], v[1] * st[1], v[2] * st[2]) for v in mdl['positions']]
        for ipos, pl, child in mo.get('attachments') or []:
            if ipos >= len(mdl['attach']):
                continue
            c, f, u = mdl['attach'][ipos]
            if max(c, f, u) >= len(P):
                continue
            o = P[c]
            vy = [P[u][k] - o[k] for k in range(3)]
            vz = [o[k] - P[f][k] for k in range(3)]
            vx = sewld.cross(vy, vz) if hasattr(sewld, 'cross') else [
                vy[1] * vz[2] - vy[2] * vz[1], vy[2] * vz[0] - vy[0] * vz[2], vy[0] * vz[1] - vy[1] * vz[0]]
            vy = [vz[1] * vx[2] - vz[2] * vx[1], vz[2] * vx[0] - vz[0] * vx[2], vz[0] * vx[1] - vz[1] * vx[0]]
            vx, vy, vz = (sewld.normalize(v) for v in (vx, vy, vz))
            m = [[vx[0], vy[0], vz[0]], [vx[1], vy[1], vz[1]], [vx[2], vy[2], vz[2]]]
            # attachment placement relative to the three reference points
            lp = sewld.mat_vec(m, pl[:3])
            local_pos = (o[0] + lp[0], o[1] + lp[1], o[2] + lp[2])
            local_rot = mat_mul(m, sewld.rotation_matrix(*pl[3:6]))
            wp = sewld.mat_vec(rot, local_pos)
            # on an animated parent the console re-places the attachment
            # every frame from the parent's animated reference vertices
            clink = None
            if aset is not None and my_index >= 0:
                clink = dict(kind=1, parent=my_index, cfu=(c, f, u), rel_pos=tuple(pl[:3]),
                             rel_rot=sewld.rotation_matrix(*pl[3:6]), pst=tuple(st))
            elif my_index >= 0:
                # rigid: fixed place relative to the parent's rotation
                crot = mat_mul(rot, local_rot)
                rt = [[rot[j][i] for j in range(3)] for i in range(3)]
                clink = dict(kind=2, parent=my_index, cfu=(0, 0, 0), rel_pos=tuple(sewld.mat_vec(rt, wp)),
                             rel_rot=mat_mul(rt, crot), pst=tuple(st))
            place(child, mat_mul(rot, local_rot), (pos[0] + wp[0], pos[1] + wp[1], pos[2] + wp[2]),
                  light, depth + 1, clink, prefab)

    byid = {e.get('id'): e for e in ents}
    item_insts = {}
    ITEMS = ('armoritem.ecl', 'healthitem.ecl', 'ammoitem.ecl', 'weaponitem.ecl')
    nenemies = 0
    for ent in ents:
        cls = ent['class'].lower()
        if ent.get('render') != 3 or ent['flags'] & ENF_BACKGROUND:
            continue
        mo = ent.get('model') or {}
        name = (mo.get('model') or '').lower()
        if 'modelholder2' in cls:
            if not name or 'cutsequences' in name:
                continue
        elif not cls.endswith(ITEMS):
            continue
        rot = sewld.rotation_matrix(*ent['placement'][3:])
        pos = ent['placement'][:3]
        first = len(instances)
        place(mo, rot, pos, floor_light(floors, pos))
        if cls.endswith(ITEMS):
            item_insts[id(ent)] = (first, len(instances) - first)
    # ---- game logic: the entities that make the level play
    # (touch fields, triggers, door controllers, moving brushes and their
    # markers, enemy spawners, enemies and enemy markers), as records the
    # console runs. Enemies become prefabs: instance trees at the origin
    # that the console copies when they spawn.
    def prop(e, cls_id, n, default=None):
        v = e['props'].get((cls_id << 8) | n)
        return v[1] if v is not None else default

    ENEMY_KINDS = {   # class: kind, walk, run, attack distance, close distance, stop distance
        'headman.ecl': (0, 2.0, 5.5, 50.0, 0.0, 8.0), 'bighead.ecl': (1, 2.0, 7.0, 50.0, 0.0, 5.0),
        'eyeman.ecl': (2, 2.0, 10.0, 100.0, 3.5, 1.5), 'boneman.ecl': (3, 3.0, 11.5, 100.0, 30.0, 2.0),
        'woman.ecl': (4, 2.0, 10.0, 50.0, 5.0, 0.0), 'walker.ecl': (5, 9.75, 9.75, 150.0, 0.0, 15.0),
    }
    ENEMY_HEALTH = {0: 19.5, 1: 20.0, 2: 60.0, 3: 125.0, 4: 100.0, 5: 150.0}
    _xs = [e['placement'] for e in ents if e.get('render') == 4 and not (e['flags'] & ENF_BACKGROUND)]
    _lo = [min(p[i] for p in _xs) - 64 for i in range(3)]
    _hi = [max(p[i] for p in _xs) + 64 for i in range(3)]
    _inside = [m for m in markers if all(_lo[i] <= m[i] <= _hi[i] for i in range(3))]
    start_marker = (_inside or markers or [world['focus']])[-1]
    LT_TOUCH, LT_TRIGGER, LT_DOOR, LT_MOVER, LT_MARKER, LT_SPAWNER, LT_ENEMY, LT_EMARKER, LT_ITEM, \
        LT_STORM, LT_START = range(1, 12)
    logic_ents = []
    for e in ents:
        c = e['class'].lower().split('\\')[-1]
        if c in ('touchfield.ecl', 'trigger.ecl', 'doorcontroller.ecl', 'movingbrushmarker.ecl',
                 'enemyspawner.ecl', 'enemymarker.ecl', 'stormcontroller.ecl') or c in ENEMY_KINDS or id(e) in mover_of \
                or id(e) in item_insts:
            logic_ents.append(e)
    lindex = {e.get('id'): i for i, e in enumerate(logic_ents)}

    def L(v):
        return lindex.get(v, -1) if isinstance(v, int) and v >= 0 else -1

    def brush_box(e):
        br = world['brushes'][e['brush']]
        rot = sewld.rotation_matrix(*e['placement'][3:])
        pos = e['placement'][:3]
        pts = []
        for sec in br['mips'][0]['sectors']:
            for v in sec['vertices']:
                w = sewld.mat_vec(rot, v)
                pts.append((w[0] + pos[0], w[1] + pos[1], w[2] + pos[2]))
        return [min(p[k] for p in pts) for k in range(3)] + [max(p[k] for p in pts) for k in range(3)]

    prefabs = []
    logic = []
    for e in logic_ents:
        c = e['class'].lower().split('\\')[-1]
        links, ints, fl = [-1] * 12, [0] * 12, [0.0] * 16
        pl = e['placement']
        if c == 'touchfield.ecl':
            ty = LT_TOUCH
            links[0], links[1] = L(prop(e, 206, 2)), L(prop(e, 206, 7))
            ints[0], ints[1], ints[2] = prop(e, 206, 3, 2), prop(e, 206, 8, 2), prop(e, 206, 4, 1)
            fl[0:6] = brush_box(e) if 'brush' in e else [pl[0] - 1, pl[1] - 1, pl[2] - 1, pl[0] + 1, pl[1] + 1, pl[2] + 1]
        elif c == 'trigger.ecl':
            ty = LT_TRIGGER
            tn = (3, 4, 5, 6, 7, 20, 21, 22, 23, 24)
            en = (8, 9, 10, 11, 12, 50, 51, 52, 53, 54)
            for k in range(10):
                links[k] = L(prop(e, 205, tn[k]))
                ints[k] = prop(e, 205, en[k], 2)
            ints[10] = prop(e, 205, 32, 1)
            ints[11] = (1 if prop(e, 205, 31, 0) else 0) | (2 if prop(e, 205, 33, 0) else 0) | \
                       (4 if prop(e, 205, 34, 0) else 0) | (8 if prop(e, 205, 36, 1) else 0)
            fl[0] = prop(e, 205, 30, 0.0)
            fl[1] = float(prop(e, 205, 42, -1))
        elif c == 'doorcontroller.ecl':
            ty = LT_DOOR
            links[0], links[1] = L(prop(e, 221, 3)), L(prop(e, 221, 4))
            ints[0], ints[1] = prop(e, 221, 8, 0), prop(e, 221, 15, 1)
            # the field is DoorController.mdl (a unit cube from the origin)
            # stretched by (width, height, width) and placed
            w, h = prop(e, 221, 5, 2.0), prop(e, 221, 6, 3.0)
            rm = sewld.rotation_matrix(*pl[3:6])
            pts = []
            for cx in (0.0, w):
                for cy in (0.0, h):
                    for cz in (0.0, w):
                        q = sewld.mat_vec(rm, (cx, cy, cz))
                        pts.append((q[0] + pl[0], q[1] + pl[1], q[2] + pl[2]))
            fl[0:6] = [min(q[k] for q in pts) for k in range(3)] + [max(q[k] for q in pts) for k in range(3)]
        elif id(e) in mover_of:
            ty = LT_MOVER
            links[0] = L(prop(e, 101, 3))
            ints[0] = mover_of[id(e)]
            ints[1] = (1 if prop(e, 101, 4, 0) else 0) | (2 if prop(e, 101, 7, 0) else 0)
            fl[0], fl[1] = prop(e, 101, 5, 1.0), prop(e, 101, 6, 0.0)
            fl[2:8] = list(pl[:6])
        elif c == 'movingbrushmarker.ecl':
            ty = LT_MARKER
            links[0] = L(prop(e, 202, 2))    # Marker: 2 is the next marker
            ints[0], ints[1] = prop(e, 102, 4, 0), prop(e, 102, 14, 0)
            ints[2] = prop(e, 102, 6, 2)
            fl[0], fl[1] = prop(e, 102, 2, -1.0), prop(e, 102, 3, -1.0)
            fl[2:8] = list(pl[:6])
        elif c == 'enemyspawner.ecl':
            ty = LT_SPAWNER
            links[0], links[1] = L(prop(e, 304, 1)), L(prop(e, 304, 13))
            ints[0], ints[1], ints[2] = prop(e, 304, 15, 0), max(prop(e, 304, 17, 1), 1), max(prop(e, 304, 8, 1), 1)
            fl[0], fl[1] = prop(e, 304, 6, 0.0), prop(e, 304, 7, 0.0)
            fl[2], fl[3], fl[4] = prop(e, 304, 9, 0.0), prop(e, 304, 16, 0.1), prop(e, 304, 5, 0.1)
            fl[5:8] = list(pl[:3])
            fl[8] = pl[3]
            fl[9:12] = list(floor_light(floors, pl[:3]))
        elif c in ENEMY_KINDS:
            ty = LT_ENEMY
            kind = ENEMY_KINDS[c]
            links[0], links[1] = L(prop(e, 310, 84)), L(prop(e, 310, 120))
            ints[0] = prop(e, 310, 85, 2)
            # templates: marked so, used by a spawner, or parked out of the level
            used = any(o['class'].lower().endswith('enemyspawner.ecl') and prop(o, 304, 1) == e.get('id')
                       for o in logic_ents) or abs(pl[0]) > 2000 or abs(pl[2]) > 2000
            ints[2], ints[3] = kind[0], 1 if (prop(e, 310, 86, 0) or used) else 0
            # prefab: the model tree at the origin, facing +z... as placed
            first = len(instances)
            if e.get('model'):
                place(e['model'], sewld.rotation_matrix(0, 0, 0), (0.0, 0.0, 0.0), (128, 128, 128), prefab=True)
            ints[1] = len(prefabs)
            prefabs.append((first, len(instances) - first))
            fl[0] = ENEMY_HEALTH[kind[0]]
            fl[1:4] = list(pl[:3])
            fl[4] = pl[3]
            fl[5:8] = list(floor_light(floors, pl[:3]))
            fl[8:13] = list(kind[1:6])
        elif id(e) in item_insts:
            # picked up when the player walks over it: hides, may trigger
            ty = LT_ITEM
            links[0] = L(prop(e, 800, 8))
            ints[0], ints[1] = item_insts[id(e)]
            ints[2] = ITEMS.index(c)
            fl[0:3] = list(pl[:3])
            fl[3] = float(prop(e, 800, 5, 0.0) or 0.0)
        elif c == 'enemymarker.ecl':
            ty = LT_EMARKER
            links[0] = L(prop(e, 202, 2))
            fl[0:3] = list(pl[:3])
        elif c == 'stormcontroller.ecl':
            # start/stop: the sky darkens over 10 s (WorldSettingsController)
            ty = LT_STORM
        logic.append((ty, links, [int(x) for x in ints], [float(x) for x in fl]))
    # the player start's target is triggered when play begins, as SE does
    # when a player appears at a PlayerMarker
    for e in ents:
        if 'playermarker' in e['class'].lower() and tuple(e['placement']) == tuple(start_marker):
            links = [-1] * 12
            links[0] = L(prop(e, 202, 2))
            logic.append((LT_START, links, [0] * 12, [0.0] * 16))
            print('start marker target: record %d' % links[0])
            break
    from collections import Counter as _C
    print('logic: %d entities %s, %d prefabs, %d movers' % (len(logic), dict(_C(r[0] for r in logic)), len(prefabs), len(movers)))
    print('models placed: %d (%d kinds)' % (nmodels, len({k[0] for k, m in model_cache.items() if m})))

    # ---- pack lightmaps tallest first, then fix up vertex lightmap UVs
    order = sorted(range(len(lightmaps)), key=lambda i: (-lightmaps[i][1], -lightmaps[i][0]))
    place = [None] * len(lightmaps)
    for i in order:
        place[i] = atlas.add(*lightmaps[i])
    regrouped = {}
    regrouped_sec = {}
    for key, (vs, ts) in batches.items():
        # a batch may now span pages: split triangles by page
        for tri, gsec in zip(ts, tri_sector[key]):
            li = vs[tri[0]][8]
            pg = place[li][0] if li >= 0 else -1
            nk = (key[0], key[1], pg, key[3], key[4], key[5], key[6])
            nb = regrouped.setdefault(nk, [[], [], {}])
            idx = []
            for vi in tri:
                if vi not in nb[2]:
                    v = list(vs[vi])
                    if v[8] >= 0:
                        _, lx, ly = place[v[8]]
                        v[5] = (lx + v[5]) / PAGE
                        v[6] = (ly + v[6]) / PAGE
                    nb[2][vi] = len(nb[0])
                    nb[0].append(v)
                idx.append(nb[2][vi])
            nb[1].append(tuple(idx))
            regrouped_sec.setdefault(nk, []).append(gsec)
    batches = {k: v[:2] for k, v in regrouped.items()}
    tri_sector = regrouped_sec

    # ---- write the level
    out = bytearray()
    out += b'SLVL' + struct.pack('<I', 4)
    # single-player start: the first marker inside the playable area (the
    # very first one is usually the intro camera room far away)
    xs = [e['placement'] for e in ents if e.get('render') == 4 and not (e['flags'] & ENF_BACKGROUND)]
    lo = [min(p[i] for p in xs) - 64 for i in range(3)]
    hi = [max(p[i] for p in xs) + 64 for i in range(3)]
    inside = [m for m in markers if all(lo[i] <= m[i] <= hi[i] for i in range(3))]
    start = (inside or markers or [world['focus']])[-1]
    bgpos = bg_viewer['placement'][:3] if bg_viewer else (0.0, 0.0, 0.0)
    out += struct.pack('<6f', *start) + struct.pack('<3f', *bgpos)
    out += struct.pack('<I', len(textures))
    for t in textures:
        # bit 0 alpha, bit 1/2 clamp u/v
        out += struct.pack('<HHI', t['w'], t['h'], (1 if t['alpha'] else 0) | (t.get('clamp', 0) << 1)) + t['rgba']
    out += struct.pack('<II', len(atlas.pages), PAGE)
    for pg in atlas.pages:
        out += pg['data']
    keys = sorted(batches.keys(), key=lambda k: (k[0], k[3], k[1], k[2]))
    out += struct.pack('<I', len(keys))
    for k in keys:
        vs, ts = batches[k]
        out += struct.pack('<BBhhhhHII', k[0], k[3], k[1], k[2], k[4], k[5], k[6], len(vs), len(ts) * 3)
        for v in vs:
            out += struct.pack('<7f', *v[:7]) + struct.pack('>I', v[7])   # RGBA bytes
            out += struct.pack('<4f', *v[9:13])
        for t in ts:
            out += struct.pack('<3I', *t)
    # models: meshes in model space, then their instances
    sdir = sun.direction if sun is not None else (0.0, -1.0, 0.0)
    out += struct.pack('<3f', *sdir)
    # animation sets: per set the model vertex count, frames, the five
    # roles (idle, walk, run, attack, death: first frame, count, seconds
    # per frame, loops), then every frame's positions and normals
    out += struct.pack('<I', len(animsets))
    for an in animsets:
        nmv = len(an['positions'][0])
        out += struct.pack('<II', nmv, len(an['positions']))
        for first, count, secs, loop in an['roles']:
            out += struct.pack('<HHfI', first, count, secs, loop)
        for fr in an['positions']:
            for v in fr:
                out += struct.pack('<3f', *v)
        for fr in an['normals']:
            for v in fr:
                out += struct.pack('<3f', *v)
    out += struct.pack('<I', len(meshes))
    for me in meshes:
        out += struct.pack('<hHfI', me['tex'], me['aset'] + 1 if me['aset'] is not None else 0, me['radius'], len(me['parts']))
        for pa in me['parts']:
            out += struct.pack('<BBHII', pa['blend'], 0, pa['flags'], len(pa['verts']), len(pa['tris']))
            for v in pa['verts']:
                out += struct.pack('<8fI', *v)
            for tr in pa['tris']:
                out += struct.pack('<3I', *tr)
    out += struct.pack('<I', len(instances))
    for ins in instances:
        out += struct.pack('<IIII', ins['near'], ins['far'], ins['tiny'], 1 if ins.get('hidden') else 0)
        out += struct.pack('<9f', *(x for row in ins['m'] for x in row))
        out += struct.pack('<3f3Bxf', *ins['pos'], *(min(int(c), 255) for c in ins['light']), ins['radius'])
        lk = ins['link']
        if lk:
            out += struct.pack('<i3HBx', lk['parent'], *lk['cfu'], lk['kind'])
            out += struct.pack('<9f3f3f3f', *(x for row in lk['rel_rot'] for x in row), *lk['rel_pos'], *lk['cst'], *lk['pst'])
        else:
            out += struct.pack('<i3HBx', -1, 0, 0, 0, 0) + bytes(72)
    # physical barriers for the visibility sets
    # static walls; floors carry the lightmap colour under their centre,
    # which lights an enemy standing on them
    out += struct.pack('<I', len(walls))
    fl_tris = []
    grid = {}
    for e in floors:
        po, verts, rot, pos = e[:4]
        wv = []
        for vi in po['tri_vertices']:
            q = sewld.mat_vec(rot, verts[vi])
            wv.append((q[0] + pos[0], q[1] + pos[1], q[2] + pos[2]))
        el = po['elements']
        for k in range(0, len(el) - 2, 3):
            a, b, c = wv[el[k]], wv[el[k + 1]], wv[el[k + 2]]
            idx = len(fl_tris)
            fl_tris.append(e)
            for gx in range(int(min(a[0], b[0], c[0]) // 16), int(max(a[0], b[0], c[0]) // 16) + 1):
                for gz in range(int(min(a[2], b[2], c[2]) // 16), int(max(a[2], b[2], c[2]) // 16) + 1):
                    lst = grid.setdefault((gx, gz), [])
                    if not lst or lst[-1] is not e:
                        lst.append(e)
    nlit = 0
    for w in walls:
        light = (128, 128, 128)
        e1 = (w[3] - w[0], w[4] - w[1], w[5] - w[2])
        e2 = (w[6] - w[0], w[7] - w[1], w[8] - w[2])
        n = sewld.cross(e1, e2)
        ln = math.sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) or 1.0
        if abs(n[1]) / ln > 0.5:
            cen = ((w[0] + w[3] + w[6]) / 3, (w[1] + w[4] + w[7]) / 3 + 0.05, (w[2] + w[5] + w[8]) / 3)
            near = grid.get((int(cen[0] // 16), int(cen[2] // 16)))
            if near:
                light = floor_light(near, cen)
                nlit += 1
        out += struct.pack('<9f3Bx', *w, *light)
    print('walls: %d, %d floors lit' % (len(walls), nlit))
    # moving brushes: placement and walls in brush space
    out += struct.pack('<I', len(movers))
    for mv in movers:
        out += struct.pack('<6fI', *mv['ent']['placement'][:6], len(mv['walls']))
        for w in mv['walls']:
            out += struct.pack('<9f', *w)
    # prefabs (instance ranges) and the logic records
    out += struct.pack('<I', len(prefabs))
    for first, count in prefabs:
        out += struct.pack('<II', first, count)
    out += struct.pack('<I', len(logic))
    for ty, links, ints, fl in logic:
        out += struct.pack('<BBh12i12i16f', ty, 0, 0, *links, *ints, *fl)
    open(out_base + '.lvl', 'wb').write(out)
    # sectors: "SEC1", sector count, polygons per sector (u16), then per
    # batch in .lvl order its triangles' sector numbers (u16)
    sec = bytearray(b'SEC1') + struct.pack('<I', len(sector_polys))
    sec += struct.pack('<%dH' % len(sector_polys), *[min(n, 65535) for n in sector_polys])
    for k in keys:
        sec += struct.pack('<I', len(tri_sector[k])) + struct.pack('<%dH' % len(tri_sector[k]), *tri_sector[k])
    open(out_base + '.sec', 'wb').write(sec)
    with open(out_base + '_meshes.txt', 'w') as f:
        names = {v: k for k, v in mesh_index.items()}
        for i, me in enumerate(meshes):
            f.write('%d\t%s\t%d\n' % (i, names[i], sum(len(pa['tris']) for pa in me['parts'])))
    print('model meshes %d (%d triangles), instances %d' % (
        len(meshes), sum(len(pa['tris']) for me in meshes for pa in me['parts']), len(instances)))
    print('textures %d, lightmap pages %d, batches %d, polygons %d, triangles %d, skipped %d'
          % (len(textures), len(atlas.pages), len(keys), stats['polys'], stats['tris'], stats['skipped']))
    print('start', start, 'background viewer', bgpos)
    # debug images
    dbg = out_base + '_debug'
    os.makedirs(dbg, exist_ok=True)
    for i, pg in enumerate(atlas.pages):
        write_png(os.path.join(dbg, 'lightmap%d.png' % i), PAGE, PAGE, bytes(pg['data']), 3)
    return world


if __name__ == '__main__':
    args = sys.argv[1:]
    scale = 1
    if '--lm-scale' in args:
        i = args.index('--lm-scale')
        scale = int(args[i + 1])
        del args[i:i + 2]
    convert(args[0], args[1], args[2], scale)
