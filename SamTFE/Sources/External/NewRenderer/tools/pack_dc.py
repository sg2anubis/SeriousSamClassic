"""Pack a .lvl level for the Dreamcast renderer.

    py -3 pack_dc.py <level.lvl> <out.dcl> [--no-vq] [--sectors <level.sec>]

With --sectors (for hosted mode), world clusters also split by the engine
sector their triangles come from, and <out.dcl>.sec gets the sector of
every cluster, so the host's own sector visibility can pick clusters.

Textures and lightmap pages go through KallistiOS's pvrtex: twiddled,
VQ compressed (about 1/6 of 16-bit size) and, for textures, mipmapped.
Non-square textures are stretched to square so the PVR can mipmap them;
texture coordinates are normalised, so nothing else changes.

Geometry is split into clusters on a grid for view culling. Inside a
cluster, triangles that share an edge become 4-vertex strips.
"""
import os
import math
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from convert import write_png

PVRTEX = r'D:\DreamSDK\opt\toolchains\dc\kos\utils\pvrtex\pvrtex.exe'
CELL = 48.0
PROP_CELL = 12.0       # props get small clusters for distance LOD


def read_lvl(path):
    d = open(path, 'rb').read()
    assert d[:4] == b'SLVL' and struct.unpack_from('<I', d, 4)[0] == 4
    p = 8
    start = struct.unpack_from('<6f', d, p); p += 24
    bg = struct.unpack_from('<3f', d, p); p += 12
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    textures = []
    for _ in range(n):
        w, h, alpha = struct.unpack_from('<HHI', d, p); p += 8
        textures.append((w, h, alpha, d[p:p + w * h * 4])); p += w * h * 4
    npg, ps = struct.unpack_from('<II', d, p); p += 8
    pages = []
    for _ in range(npg):
        pages.append(d[p:p + ps * ps * 3]); p += ps * ps * 3
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    batches = []
    for _ in range(n):
        layer, blend, tex, page, d1, d2, flags, nv, ni = struct.unpack_from('<BBhhhhHII', d, p); p += 20
        vs = [struct.unpack_from('<7f4B4f', d, p + i * 48) for i in range(nv)]; p += nv * 48
        idx = struct.unpack_from('<%dI' % ni, d, p); p += ni * 4
        batches.append(dict(layer=layer, blend=blend, tex=tex, page=page, d1=d1, d2=d2, flags=flags, verts=vs, idx=idx))
    sun = struct.unpack_from('<3f', d, p); p += 12
    animsets = []
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    for _ in range(n):
        nmv, nfr = struct.unpack_from('<II', d, p); p += 8
        roles = [struct.unpack_from('<HHfI', d, p + i * 12) for i in range(5)]; p += 60
        pos, nrm = [], []
        for _ in range(nfr):
            pos.append([struct.unpack_from('<3f', d, p + i * 12) for i in range(nmv)]); p += nmv * 12
        for _ in range(nfr):
            nrm.append([struct.unpack_from('<3f', d, p + i * 12) for i in range(nmv)]); p += nmv * 12
        animsets.append(dict(roles=roles, positions=pos, normals=nrm))
    meshes = []
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    for _ in range(n):
        tex, aset, radius, nparts = struct.unpack_from('<hHfI', d, p); p += 12
        parts = []
        for _ in range(nparts):
            blend, _, flags, nv, nt = struct.unpack_from('<BBHII', d, p); p += 12
            vs = [struct.unpack_from('<8fI', d, p + i * 36) for i in range(nv)]; p += nv * 36
            tris = [struct.unpack_from('<3I', d, p + i * 12) for i in range(nt)]; p += nt * 12
            parts.append(dict(blend=blend, flags=flags, verts=vs, tris=tris))
        meshes.append(dict(tex=tex, radius=radius, parts=parts, aset=aset - 1))
    instances = []
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    for _ in range(n):
        near, far, tiny, iflags = struct.unpack_from('<IIII', d, p); p += 16
        m = struct.unpack_from('<9f', d, p); p += 36
        px, py, pz, r, g, b, radius = struct.unpack_from('<3f3Bxf', d, p); p += 20
        link = d[p:p + 84]; p += 84
        instances.append(dict(link=link, near=near, far=far, tiny=tiny, flags=iflags, m=m, pos=(px, py, pz),
                              light=(r, g, b), radius=radius))
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    walls = [struct.unpack_from('<9f3Bx', d, p + i * 40) for i in range(n)]; p += n * 40
    movers = []
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    for _ in range(n):
        place = struct.unpack_from('<6f', d, p); nw = struct.unpack_from('<I', d, p + 24)[0]; p += 28
        movers.append(dict(place=place, walls=[struct.unpack_from('<9f', d, p + i * 36) for i in range(nw)])); p += nw * 36
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    prefabs = [struct.unpack_from('<II', d, p + i * 8) for i in range(n)]; p += n * 8
    n = struct.unpack_from('<I', d, p)[0]; p += 4
    logic = d[p:p + n * 164]; p += n * 164
    return dict(start=start, bg=bg, textures=textures, pages=pages, page_size=ps, batches=batches,
                sun=sun, animsets=animsets, meshes=meshes, instances=instances, walls=walls,
                movers=movers, prefabs=prefabs, nlogic=n, logic=logic)


def stretch_square(w, h, rgba):
    s = max(w, h)
    if w == h:
        return s, rgba
    out = bytearray(s * s * 4)
    for y in range(s):
        sy = y * h // s
        for x in range(s):
            sx = x * w // s
            o = (sy * w + sx) * 4
            out[(y * s + x) * 4:(y * s + x) * 4 + 4] = rgba[o:o + 4]
    return s, bytes(out)


def pvrtex(png, dt, fmt, mip, vq):
    args = [PVRTEX, '-i', png, '-o', dt, '-f', fmt]
    if mip:
        args += ['-m']
    if vq:
        args += ['-c']
    # The Windows build writes the file in text mode: every LF became CR LF
    # and it then reports a size mismatch. Undo the translation exactly.
    subprocess.run(args, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    data = open(dt, 'rb').read().replace(b'\r\n', b'\n')
    if data[:4] != b'DcTx' or struct.unpack_from('<I', data, 4)[0] != len(data):
        raise RuntimeError('pvrtex failed for %s' % png)
    return data


FL_TWOSIDED = 64
CONE_DEG = 35.0


def tri_normal(tr, vs):
    a, b, c = (vs[v][:3] for v in tr)
    e1 = [b[k] - a[k] for k in range(3)]
    e2 = [c[k] - a[k] for k in range(3)]
    n = (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0])
    l = math.sqrt(sum(x * x for x in n)) or 1.0
    return tuple(x / l for x in n)


def split_by_normal(tris, vs):
    """Group triangles whose normals lie within CONE_DEG of a seed normal.
    Each group gets a cone (axis, k) where every normal n satisfies
    |n - axis| <= k, so the renderer can skip a group seen from behind."""
    cos_lim = math.cos(math.radians(CONE_DEG))
    groups = []
    for tr in tris:
        n = tri_normal(tr, vs)
        for g in groups:
            if sum(n[k] * g[0][k] for k in range(3)) >= cos_lim:
                g[1].append((tr, n))
                break
        else:
            groups.append((n, [(tr, n)]))
    out = []
    for seed, members in groups:
        s = [sum(n[k] for _, n in members) for k in range(3)]
        l = math.sqrt(sum(x * x for x in s)) or 1.0
        axis = tuple(x / l for x in s)
        k = max(math.sqrt(sum((n[i] - axis[i]) ** 2 for i in range(3))) for _, n in members)
        out.append(([tr for tr, _ in members], axis + (k + 1e-3,)))
    return out


def bounding_sphere(pts):
    lo = [min(p[k] for p in pts) for k in range(3)]
    hi = [max(p[k] for p in pts) for k in range(3)]
    c = [(lo[k] + hi[k]) * 0.5 for k in range(3)]
    r = max(math.sqrt(sum((p[k] - c[k]) ** 2 for k in range(3))) for p in pts)
    return tuple(c) + (r + 1e-3,)


FOCAL = 320.0          # pixels, 640 wide at 90 degrees
DETAIL_BIAS = 3        # the engine's wld_iDetailRemovingBias


def texel_density(tris, vs, uvo, w, h):
    """Largest texels per world unit of UV set uvo over the triangles."""
    best = 0.0
    for tr in tris:
        p = [vs[v][:3] for v in tr]
        q = [vs[v][uvo:uvo + 2] for v in tr]
        e1 = [p[1][k] - p[0][k] for k in range(3)]
        e2 = [p[2][k] - p[0][k] for k in range(3)]
        # orthonormal basis of the triangle's plane
        l1 = math.sqrt(sum(x * x for x in e1))
        if l1 < 1e-6:
            continue
        a = [x / l1 for x in e1]
        d = sum(e2[k] * a[k] for k in range(3))
        bv = [e2[k] - d * a[k] for k in range(3)]
        lb = math.sqrt(sum(x * x for x in bv))
        if lb < 1e-6:
            continue
        # uv = J * (s, t): columns from the two edges
        du1, dv1 = (q[1][0] - q[0][0]) * w, (q[1][1] - q[0][1]) * h
        du2, dv2 = (q[2][0] - q[0][0]) * w, (q[2][1] - q[0][1]) * h
        # edge1 = (l1, 0), edge2 = (d, lb)
        ja, jc = du1 / l1, dv1 / l1
        jb, jd = (du2 - ja * d) / lb, (dv2 - jc * d) / lb
        # largest singular value of [[ja, jb], [jc, jd]]
        s1 = ja * ja + jb * jb + jc * jc + jd * jd
        det = ja * jd - jb * jc
        best = max(best, math.sqrt((s1 + math.sqrt(max(s1 * s1 - 4 * det * det, 0.0))) / 2))
    return best


def detail_distance(tris, vs, uvo, tex):
    """Distance beyond which the engine drops an equalized detail layer:
    when its mip level (plus the removal bias) reaches the last mip,
    i.e. one pixel covers size / 2^bias texels."""
    if tex < 0:
        return 0.0
    w, h = tex_sizes[tex]
    tpu = texel_density(tris, vs, uvo, w, h)
    if tpu <= 0:
        return 1e6
    s = max(w, h)
    return min(FOCAL * (s / 2 ** DETAIL_BIAS) / tpu, 1e6)


tex_sizes = []


def same_winding(tr, a, b, c):
    """(a, b, c) is tr or one of its rotations."""
    return (a, b, c) in ((tr[0], tr[1], tr[2]), (tr[1], tr[2], tr[0]), (tr[2], tr[0], tr[1]))


def make_strips(tris, keep_winding=False):
    """Greedy triangle strips: start at the triangle with the fewest free
    neighbours, keep extending across the edge formed by the last two
    vertices. Max 255 long. With keep_winding, a triangle joins a strip
    only where the strip's alternating order keeps its own winding, so the
    PVR can cull back faces (world polygons the engine shows one-sided)."""
    edge_tris = {}
    for i, tr in enumerate(tris):
        for e in ((tr[0], tr[1]), (tr[1], tr[2]), (tr[2], tr[0])):
            edge_tris.setdefault(frozenset(e), []).append(i)
    used = [False] * len(tris)

    def free_neighbours(i):
        tr = tris[i]
        n = 0
        for e in ((tr[0], tr[1]), (tr[1], tr[2]), (tr[2], tr[0])):
            n += sum(1 for j in edge_tris[frozenset(e)] if j != i and not used[j])
        return n

    def next_tri(a, b):
        for j in edge_tris.get(frozenset((a, b)), ()):
            if not used[j]:
                return j
        return None

    strips = []
    order = sorted(range(len(tris)), key=free_neighbours)
    for start in order:
        if used[start]:
            continue
        used[start] = True
        tr = tris[start]
        # try the three rotations, keep the longest strip
        best = None
        for rot in range(3):
            a, b, c = tr[rot], tr[(rot + 1) % 3], tr[(rot + 2) % 3]
            strip = [a, b, c]
            taken = []
            while len(strip) < 255:
                j = next_tri(strip[-2], strip[-1])
                if j is None:
                    break
                used[j] = True
                taken.append(j)
                d = [v for v in tris[j] if v != strip[-2] and v != strip[-1]]
                if len(d) != 1:
                    break
                if keep_winding:
                    i = len(strip) - 2
                    w = (strip[-2], strip[-1], d[0]) if i % 2 == 0 else (strip[-1], strip[-2], d[0])
                    if not same_winding(tris[j], *w):
                        used[j] = False
                        taken.pop()
                        break
                strip.append(d[0])
            for j in taken:
                used[j] = False
            if best is None or len(strip) > len(best[0]):
                best = (strip, taken)
        for j in best[1]:
            used[j] = True
        strips.append(tuple(best[0]))
    return strips


def spread(points, n):
    """Up to n of the points, far from each other (farthest point order)."""
    if len(points) <= n:
        return points
    pick = [points[0]]
    d = [sum((a - b) ** 2 for a, b in zip(p, pick[0])) for p in points]
    while len(pick) < n:
        i = max(range(len(points)), key=d.__getitem__)
        pick.append(points[i])
        q = points[i]
        d = [min(dd, sum((a - b) ** 2 for a, b in zip(p, q))) for p, dd in zip(points, d)]
    return pick


PVS_POINTS = 64


def compute_pvs(lvl, groups, cluster_keys, tmp):
    """Visibility sets from the places the player can reach (tools/pvs.c).
    Occluders are the opaque world triangles; targets are the clusters (in
    file order) then the model instances."""
    occ = bytearray()
    nocc = 0
    pts_by_key = {}
    cindex = {k: i for i, k in enumerate(cluster_keys)}
    for (key, bi), tris in groups.items():
        b = lvl['batches'][bi]
        vs = b['verts']
        cid = cindex[key] if key[0] == 0 else -1
        opaque = (b['layer'] == 0 and b['blend'] == 0 and not (b['flags'] & FL_TWOSIDED)
                  and (b['tex'] < 0 or not (lvl['textures'][b['tex']][2] & 1)))
        for tr in tris:
            a, bb, c = (vs[v][:3] for v in tr)
            # mask 1: blocks sight; see-through ones are only tested
            if opaque or cid >= 0:
                occ += struct.pack('<9fIi', *a, *bb, *c, 1 if opaque else 0, cid)
                nocc += 1
            if key[0] != 0:
                continue
            e1 = [bb[k] - a[k] for k in range(3)]
            e2 = [c[k] - a[k] for k in range(3)]
            n = [e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]]
            l = math.sqrt(sum(x * x for x in n)) or 1.0
            n = [x / l * 0.05 for x in n]
            cen = [(a[k] + bb[k] + c[k]) / 3 for k in range(3)]
            lst = pts_by_key.setdefault(key, [])
            lst.append(tuple(cen[k] + n[k] for k in range(3)))
            for v in (a, bb, c):
                lst.append(tuple(v[k] * 0.9 + cen[k] * 0.1 + n[k] for k in range(3)))
            # large triangles: also a grid of points about 6 m apart
            edge = max(math.sqrt(sum(x * x for x in e1)), math.sqrt(sum(x * x for x in e2)))
            steps = min(int(edge / 6.0), 12)
            for i in range(1, steps):
                for j in range(1, steps - i):
                    u, v = i / steps, j / steps
                    lst.append(tuple(a[k] + e1[k] * u + e2[k] * v + n[k] for k in range(3)))
    for w in lvl['walls']:
        occ += struct.pack('<9fIi', *w[:9], 2, -1)
        nocc += 1
    inp = bytearray(b'PVSI') + struct.pack('<I', nocc) + occ + struct.pack('<3f', *lvl['start'][:3])
    targets = 0
    body = bytearray()
    for key in cluster_keys:
        pts = list(dict.fromkeys(pts_by_key.get(key, [])))
        if not pts:
            body += struct.pack('<4fI', 0, 0, 0, 0, 0)       # always drawn
        else:
            lo = [min(p[k] for p in pts) for k in range(3)]
            hi = [max(p[k] for p in pts) for k in range(3)]
            c = [(lo[k] + hi[k]) / 2 for k in range(3)]
            r = math.sqrt(sum((hi[k] - c[k]) ** 2 for k in range(3)))
            pts = spread(pts, PVS_POINTS)
            body += struct.pack('<4fI', *c, r, len(pts))
            for p in pts:
                body += struct.pack('<3f', *p)
        targets += 1
    ipts = []
    for ins in lvl['instances']:
        c, r = ins['pos'], ins['radius']
        # centre, the six axis ends and eight diagonal points of the sphere
        pts = [c] + [tuple(c[k] + s * 0.9 * r * (k == ax) for k in range(3)) for ax in range(3) for s in (-1, 1)]
        pts += [(c[0] + sx * 0.5 * r, c[1] + sy * 0.5 * r, c[2] + sz * 0.5 * r)
                for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
        ipts.append(pts)
    # an attachment of an animated model is drawn only with its parent, so
    # the parent counts as seen when any of its attachments is
    for i, ins in enumerate(lvl['instances']):
        parent = struct.unpack_from('<i', ins['link'], 0)[0]
        while parent >= 0:
            ipts[parent] = ipts[parent] + ipts[i][:15]
            parent = struct.unpack_from('<i', lvl['instances'][parent]['link'], 0)[0]
    for ins, pts in zip(lvl['instances'], ipts):
        c, r = ins['pos'], ins['radius']
        r = max([r] + [math.sqrt(sum((p[k] - c[k]) ** 2 for k in range(3))) for p in pts])
        body += struct.pack('<4fI', *c, r, len(pts))
        for p in pts:
            body += struct.pack('<3f', *p)
        targets += 1
    inp += struct.pack('<I', targets) + body + struct.pack('<I', len(cluster_keys))
    here = os.path.dirname(os.path.abspath(__file__))
    exe = os.path.join(here, 'pvs.exe')
    src = os.path.join(here, 'pvs.c')
    gcc = os.environ.get('HOST_GCC', 'D:/DreamSDK/mingw64/bin/gcc.exe')
    if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
        subprocess.check_call([gcc, '-O2', '-fopenmp', '-static', src, '-o', exe])
    # the same input gives the same sets: reuse them (the search takes
    # about half an hour)
    import hashlib
    key = hashlib.sha1(bytes(inp) + open(src, 'rb').read()).hexdigest()
    cache = os.path.join(here, '..', 'out', 'pvs_cache', key + '.pvs')
    if os.path.exists(cache) and not os.environ.get('PVS_DEBUG'):
        print('pvs: from the cache')
        return open(cache, 'rb').read()
    if os.environ.get('PVS_SEED'):
        # sets computed from this same input before the cache existed
        d = open(os.environ['PVS_SEED'], 'rb').read()
        data = d[d.index(b'PVS2'):]
        os.makedirs(os.path.dirname(cache), exist_ok=True)
        open(cache, 'wb').write(data)
        return data
    fin, fout = os.path.join(tmp, 'pvs.in'), os.path.join(tmp, 'pvs.out')
    open(fin, 'wb').write(inp)
    subprocess.check_call([exe, fin, fout])
    data = open(fout, 'rb').read()
    os.makedirs(os.path.dirname(cache), exist_ok=True)
    open(cache, 'wb').write(data)
    print('pvs: %d bytes' % len(data))
    return data


def main():
    args = sys.argv[1:]
    vq = '--no-vq' not in args
    sec_path = None
    if '--sectors' in args:
        i = args.index('--sectors')
        sec_path = args[i + 1]
        del args[i:i + 2]
    args = [a for a in args if not a.startswith('--')]
    lvl = read_lvl(args[0])
    tex_sizes.extend((w, h) for (w, h, _, _) in lvl['textures'])
    out_path = args[1]
    tmp = tempfile.mkdtemp(prefix='dcl_')

    blobs = []
    for i, (w, h, alpha, rgba) in enumerate(lvl['textures']):
        s, sq = stretch_square(w, h, rgba)
        png = os.path.join(tmp, 't%d.png' % i)
        write_png(png, s, s, sq, 4)
        fmt = 'argb4444' if alpha & 1 else 'rgb565'
        blobs.append(pvrtex(png, os.path.join(tmp, 't%d.dt' % i), fmt, True, vq))
    page_blobs = []
    ps = lvl['page_size']
    for i, pg in enumerate(lvl['pages']):
        png = os.path.join(tmp, 'l%d.png' % i)
        write_png(png, ps, ps, pg, 3)
        page_blobs.append(pvrtex(png, os.path.join(tmp, 'l%d.dt' % i), 'rgb565', False, vq))

    # clusters
    # triangles go to grid clusters by centre, then become strips per
    # cluster and batch
    nsec, sec_polys, tri_sec = 0, (), None
    if sec_path:
        sd = open(sec_path, 'rb').read()
        assert sd[:4] == b'SEC1'
        nsec = struct.unpack_from('<I', sd, 4)[0]
        sec_polys = struct.unpack_from('<%dH' % nsec, sd, 8)
        q = 8 + 2 * nsec
        tri_sec = []
        for b in lvl['batches']:
            n = struct.unpack_from('<I', sd, q)[0]
            tri_sec.append(struct.unpack_from('<%dH' % n, sd, q + 4))
            q += 4 + 2 * n
            assert n * 3 == len(b['idx'])
    groups = {}
    for bi, b in enumerate(lvl['batches']):
        vs = b['verts']
        idx = b['idx']
        cell = CELL if b['layer'] < 2 else PROP_CELL
        for i in range(0, len(idx), 3):
            tr = idx[i:i + 3]
            cx = sum(vs[v][0] for v in tr) / 3
            cy = sum(vs[v][1] for v in tr) / 3
            cz = sum(vs[v][2] for v in tr) / 3
            key = (b['layer'], int(cx // cell), int(cy // cell), int(cz // cell))
            if b['layer'] >= 16:        # a moving brush: one cluster, in brush space
                key = (b['layer'], 0, 0, 0)
            if tri_sec is not None:     # hosted: one engine sector per world cluster
                key = key + (tri_sec[bi][i // 3] if b['layer'] == 0 else 0xffff,)
            groups.setdefault((key, bi), []).append(tr)
    clusters = {}
    ntris = nstrip_verts = 0
    for (key, bi), tris in groups.items():
        b = lvl['batches'][bi]
        vs = b['verts']
        cl = clusters.setdefault(key, {})
        bkey = (b['layer'], b['blend'], b['tex'], b['page'], b['d1'], b['d2'], b['flags'])
        # weld identical vertices so neighbouring polygons share edges
        weld, remap = {}, {}
        for tr in tris:
            for v in tr:
                if v not in remap:
                    remap[v] = weld.setdefault(vs[v], v)
        tris = [tuple(remap[v] for v in tr) for tr in tris]
        tris = [tr for tr in tris if len(set(tr)) == 3]
        cullable = b['layer'] == 0 and not (b['flags'] & FL_TWOSIDED)
        for sub, cone in split_by_normal(tris, vs) if cullable else [(tris, None)]:
            pts = [vs[v][:3] for tr in sub for v in tr]
            sph = bounding_sphere(pts)
            sph = sph + (detail_distance(sub, vs, 11, b['d1']), detail_distance(sub, vs, 13, b['d2']))
            for strip in make_strips(sub, cone is not None):
                cl.setdefault(bkey + (cone, sph), []).append([vs[v] for v in strip])
                nstrip_verts += len(strip)
        ntris += len(tris)
    print('strips: %d triangles in %d vertices (%.2f per triangle)' % (ntris, nstrip_verts, nstrip_verts / max(ntris, 1)))

    out = bytearray(b'DCL4')
    out += struct.pack('<6f3f', *lvl['start'], *lvl['bg'])
    out += struct.pack('<III', len(blobs), len(page_blobs), len(clusters))
    # each blob: u32 size, then the .DT data starting on a 32-byte boundary
    # bits 30/31 of the size: clamp u / v
    clamps = [(a >> 1) & 3 for (_, _, a, _) in lvl['textures']] + [0] * len(page_blobs)
    for blob, cl in zip(blobs + page_blobs, clamps):
        while len(out) % 32 != 28:
            out += b'\0'
        out += struct.pack('<I', len(blob) | (cl << 30)) + blob
    while len(out) % 32:
        out += b'\0'
    nverts = 0
    for key in sorted(clusters):
        cl = clusters[key]
        allv = [v for strips in cl.values() for s in strips for v in s]
        lo = [min(v[k] for v in allv) for k in range(3)]
        hi = [max(v[k] for v in allv) for k in range(3)]
        out += struct.pack('<6fII', *lo, *hi, key[0], len(cl))
        for (layer, blend, tex, page, d1, d2, flags, cone, sph), strips in \
                sorted(cl.items(), key=lambda kv: kv[0][1:7]):
            nv = sum(len(s) for s in strips)
            out += struct.pack('<BBhhhhHII', layer, blend, tex, page, d1, d2, flags, len(strips), nv)
            # back-face cone: axis and slack k (k > 2 never culls), sphere
            # then the distances where shade layers 1 and 2 stop
            out += struct.pack('<4f4f2f', *(cone or (0.0, 0.0, 0.0, 9.0)), *sph)
            out += bytes(len(s) for s in strips)
            while len(out) % 4:
                out += b'\0'
            for s in strips:
                for v in s:
                    r, g, bl, a = v[7:11]
                    out += struct.pack('<7fI4f', *v[:7], (a << 24) | (r << 16) | (g << 8) | bl, *v[11:15])
            nverts += nv
    # models: each mesh part as strips in model space; vertex = position,
    # UV, normal as signed bytes (24 bytes)
    # animation sets: frames as int16 positions (value * scale + offset)
    # and signed-byte normals; roles: first frame, count, seconds, loops
    out += struct.pack('<3fI', *lvl['sun'], len(lvl['animsets']))
    for an in lvl['animsets']:
        allp = [v for fr in an['positions'] for v in fr]
        lo = [min(v[k] for v in allp) for k in range(3)]
        hi = [max(v[k] for v in allp) for k in range(3)]
        sc = [max(hi[k] - lo[k], 1e-6) / 65535.0 for k in range(3)]
        off = [lo[k] + 32768.0 * sc[k] for k in range(3)]
        nmv = len(an['positions'][0])
        out += struct.pack('<II3f3f', nmv, len(an['positions']), *sc, *off)
        for first, count, secs, loop in an['roles']:
            out += struct.pack('<HHfI', first, count, secs, loop)
        for fr in an['positions']:
            for v in fr:
                out += struct.pack('<3h', *(max(-32768, min(32767, int(round((v[k] - off[k]) / sc[k])))) for k in range(3)))
        while len(out) % 4:
            out += b'\0'
        for fr in an['normals']:
            for v in fr:
                out += struct.pack('<3bx', *(max(-127, min(127, int(round(c * 127)))) for c in v))
    out += struct.pack('<I', len(lvl['meshes']))
    mverts = 0
    for me in lvl['meshes']:
        an = me['aset'] >= 0
        out += struct.pack('<hHfI', me['tex'], me['aset'] + 1, me['radius'], len(me['parts']))
        for pa in me['parts']:
            vs = pa['verts']
            weld, remap = {}, {}
            for i, v in enumerate(vs):
                remap[i] = weld.setdefault(v, i)
            tris = [tuple(remap[v] for v in tr) for tr in pa['tris']]
            tris = [tr for tr in tris if len(set(tr)) == 3]
            strips = make_strips(tris)
            nv = sum(len(s) for s in strips)
            out += struct.pack('<BBHII', pa['blend'], 0, pa['flags'], len(strips), nv)
            out += bytes(len(s) for s in strips)
            while len(out) % 4:
                out += b'\0'
            for s in strips:
                for i in s:
                    x, y, z, u, v, nx, ny, nz, fi = vs[i]
                    out += struct.pack('<5f3bx', x, y, z, u, v, *(max(-127, min(127, int(round(c * 127)))) for c in (nx, ny, nz)))
            if an:
                # model vertex of every strip vertex, for the animation
                for s in strips:
                    for i in s:
                        out += struct.pack('<H', vs[i][8])
                while len(out) % 4:
                    out += b'\0'
            mverts += nv
    out += struct.pack('<I', len(lvl['instances']))
    for ins in lvl['instances']:
        out += struct.pack('<HHHH9f3f3Bxf', ins['near'], ins['far'], ins['tiny'], ins['flags'], *ins['m'], *ins['pos'], *ins['light'], ins['radius'])
        out += ins['link']      # parent, reference vertices, relative placement, stretches
    print('models: %d meshes, %d strip vertices, %d instances' % (len(lvl['meshes']), mverts, len(lvl['instances'])))
    # collision: static walls, then each moving brush in its own space
    out += b'COLL' + struct.pack('<I', len(lvl['walls']))
    for w in lvl['walls']:
        out += struct.pack('<9f3Bx', *w)
    out += struct.pack('<I', len(lvl['movers']))
    for mv in lvl['movers']:
        out += struct.pack('<6fI', *mv['place'], len(mv['walls']))
        for w in mv['walls']:
            out += struct.pack('<9f', *w)
    # prefabs and logic records (164 bytes each)
    out += b'LOGC' + struct.pack('<I', len(lvl['prefabs']))
    for first, count in lvl['prefabs']:
        out += struct.pack('<II', first, count)
    out += struct.pack('<I', lvl['nlogic']) + lvl['logic']
    print('collision: %d walls, %d movers; logic %d records, %d prefabs' % (
        len(lvl['walls']), len(lvl['movers']), lvl['nlogic'], len(lvl['prefabs'])))
    if os.environ.get('PVS_SKIP'):
        out += b'NOPV'
    else:
        out += compute_pvs(lvl, groups, sorted(clusters), tmp)
    open(out_path, 'wb').write(out)
    if tri_sec is not None:
        # "SEC1", sector count, cluster count, polygons per sector, then
        # each cluster's sector (0xffff: not a world cluster)
        ck = sorted(clusters)
        sec = bytearray(b'SEC1') + struct.pack('<II', nsec, len(ck))
        sec += struct.pack('<%dH' % nsec, *sec_polys) + struct.pack('<%dH' % len(ck), *[k[-1] for k in ck])
        while len(sec) % 4:
            sec.append(0)
        open(out_path + '.sec', 'wb').write(sec)
        print('sectors: %d, world clusters by sector: %d' % (nsec, sum(1 for k in ck if k[-1] != 0xffff)))
    tex_bytes = sum(len(b) for b in blobs)
    lm_bytes = sum(len(b) for b in page_blobs)
    print('dcl: %d bytes; textures %d KB, lightmaps %d KB, clusters %d, vertices %d'
          % (len(out), tex_bytes // 1024, lm_bytes // 1024, len(clusters), nverts))


if __name__ == '__main__':
    main()
