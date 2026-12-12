"""Read Serious Engine 1 models (.mdl, CModelData, GPL engine format).

Only what a static prop needs: the vertices of one animation frame, the
first (most detailed) mip model's polygons with texture coordinates, and
the mapping surfaces (translucency, double-sided, colour).
"""
import struct

STT_OPAQUE, STT_TRANSLUCENT, STT_ALPHAGOURAUD, STT_ADD, STT_TRANSPARENT, STT_MULTIPLY = range(6)
SRF_DOUBLESIDED = 1 << 0
SRF_INVISIBLE = 1 << 3
MF_COMPRESSED_16BIT = 1 << 4

VERSIONS = [b'V002', b'V003', b'V004', b'V005', b'V006', b'V007', b'V008', b'V009', b'V010']


class R:
    def __init__(self, data):
        self.d = data
        self.p = 0

    def id(self):
        v = self.d[self.p:self.p + 4]
        self.p += 4
        return v

    def peek(self):
        return self.d[self.p:self.p + 4]

    def expect(self, cid):
        got = self.id()
        if got != cid:
            raise ValueError('expected %s at %d, got %r' % (cid, self.p - 4, got))

    def i32(self):
        v = struct.unpack_from('<i', self.d, self.p)[0]
        self.p += 4
        return v

    def u32(self):
        v = struct.unpack_from('<I', self.d, self.p)[0]
        self.p += 4
        return v

    def f32(self, n=1):
        v = struct.unpack_from('<%df' % n, self.d, self.p)
        self.p += 4 * n
        return v if n > 1 else v[0]

    def string(self):
        n = self.i32()
        s = self.d[self.p:self.p + n].decode('latin-1')
        self.p += n
        return s

    def filename(self):
        if self.peek() == b'DFNM':
            self.p += 4
        return self.string()

    def chunk(self, cid, size):
        self.expect(cid)
        n = self.u32()
        if n != size:
            raise ValueError('%s size %d, expected %d' % (cid, n, size))
        v = self.d[self.p:self.p + n]
        self.p += n
        return v


def read_mip(r, per_surface, surface_colors):
    npoly = struct.unpack('<i', r.chunk(b'IPOL', 4))[0]
    polys = []
    for _ in range(npoly):
        cid = r.id()
        if cid == b'MDPL':
            nv = struct.unpack('<i', r.chunk(b'IMPV', 4))[0]
        elif cid == b'MDP2':
            nv = r.i32()
        else:
            raise ValueError('bad polygon chunk %r' % cid)
        verts = [(r.i32(), r.i32()) for _ in range(nv)]     # (frame vertex, texture vertex)
        flags = r.u32()
        color = r.u32()
        surface = r.i32()
        if cid == b'MDPL':
            r.u32(); r.u32()
        polys.append(dict(verts=verts, flags=flags, color=color, surface=surface))
    ntv = r.i32()
    tverts = []
    if per_surface:
        cid = r.id()
        r.u32()
        for _ in range(ntv):
            r.f32(3)
            uv = struct.unpack_from('<ii', r.d, r.p); r.p += 8
            r.i32(); r.i32()
            if cid == b'TXV2':
                r.f32(6)
            tverts.append(uv)
    else:
        r.expect(b'TXVT')
        r.u32()
        for _ in range(ntv):
            r.f32(3)
            uv = struct.unpack_from('<ii', r.d, r.p); r.p += 8
            r.i32()
            tverts.append(uv)
    nsurf = r.i32()
    surfaces = []
    for _ in range(nsurf):
        s = dict(name=r.string())
        r.f32(3); r.f32(3); r.f32()
        s['shading'] = 0
        s['translucency'] = STT_OPAQUE
        s['flags'] = 0
        s['color'] = 0xffffffff
        if per_surface:
            s['shading'] = r.i32()
            s['translucency'] = r.i32()
            s['flags'] = r.u32()
            n = r.i32(); r.p += 4 * n
            n = r.i32(); r.p += 4 * n
            s['color'] = r.u32()
        if surface_colors:
            s['diffuse'] = r.u32()
            r.u32(); r.u32(); r.u32(); r.u32(); r.u32()
        surfaces.append(s)
    return dict(polygons=polys, tverts=tverts, surfaces=surfaces)


def skip_mip_rest(r, has_patches):
    if has_patches:
        r.u32()                         # mip flags
        npatch = r.i32()
        for _ in range(npatch):
            n = r.i32()
            if n:
                r.chunk(b'OCPL', 4 * n)


def read_mdl(data, frame=0, anim_frames=()):
    r = R(data)
    r.expect(b'MDAT')
    ver = VERSIONS.index(r.id())
    saved_center = ver >= 1
    patches_poly = ver >= 3
    per_surface = ver >= 4
    flags_on_start = ver >= 6
    diffuse = ver >= 8
    flags = r.u32() if flags_on_start else 0
    nverts = struct.unpack('<i', r.chunk(b'IVTX', 4))[0]
    nframes = struct.unpack('<i', r.chunk(b'IFRM', 4))[0]
    cid = r.peek()
    if cid in (b'AV17', b'AV16'):
        r.id()
        size = r.u32()
        raw = r.d[r.p:r.p + size]
        r.p += size
        stride = 8
        fv = [struct.unpack_from('<3h', raw, (frame * nverts + i) * stride) for i in range(nverts)]
        afv = [[struct.unpack_from('<3h', raw, (f * nverts + i) * stride) for i in range(nverts)] for f in anim_frames]
        bits16 = True
    else:
        raw = r.chunk(b'AFVX', nverts * nframes * 4)
        fv = [struct.unpack_from('<3b', raw, (frame * nverts + i) * 4) for i in range(nverts)]
        afv = [[struct.unpack_from('<3b', raw, (f * nverts + i) * 4) for i in range(nverts)] for f in anim_frames]
        bits16 = False
    r.chunk(b'AFIN', nframes * 24)
    r.chunk(b'AMMV', nverts * 12)
    r.chunk(b'AVMK', nverts * 4)
    nmips = struct.unpack('<i', r.chunk(b'IMIP', 4))[0]
    r.chunk(b'FMIP', 32 * 4)
    mips = []
    for _ in range(nmips):
        mips.append(read_mip(r, per_surface, diffuse))
        skip_mip_rest(r, patches_poly)
    cid = r.peek()
    if cid == b'STMK':
        existing = struct.unpack('<I', r.chunk(b'STMK', 4))[0]
        for i in range(32):
            if existing & (1 << i):
                r.filename()
    elif cid == b'PTC2':
        r.id()
        for _ in range(32):
            r.string(); r.filename(); r.i32(); r.i32(); r.f32()
    width = struct.unpack('<i', r.chunk(b'STXW', 4))[0]
    height = struct.unpack('<i', r.chunk(b'STXH', 4))[0]
    if cid == b'STMK':
        r.expect(b'POSS'); n = r.u32(); r.p += n
    if not flags_on_start:
        flags = r.u32()
    r.u32()                                  # shadow quality
    stretch = r.f32(3)
    center = r.f32(3) if saved_center else (0.0, 0.0, 0.0)
    positions = [(v[0] * stretch[0] + center[0], v[1] * stretch[1] + center[1],
                  v[2] * stretch[2] + center[2]) for v in fv]
    frame_positions = [[(v[0] * stretch[0] + center[0], v[1] * stretch[1] + center[1],
                         v[2] * stretch[2] + center[2]) for v in fr] for fr in afv]
    # collision boxes, attachment points, colour names, animations
    attach, anims = [], []
    try:
        if ver >= 2:
            for _ in range(r.i32()):
                r.f32(3); r.f32(3); r.string()
        else:
            r.f32(3); r.f32(3)
        if r.peek() == b'COLI':
            r.id(); r.i32()
        if ver >= 3:
            for _ in range(r.i32()):
                c, f, u = r.i32(), r.i32(), r.i32()
                r.f32(3); r.f32(3)          # editor placement, unused
                attach.append((c, f, u))
        r.chunk(b'ICLN', 4)
        ncol = struct.unpack_from('<i', r.d, r.p - 4)[0]
        for _ in range(ncol):
            r.i32(); r.string()
        r.expect(b'ADAT')
        for _ in range(r.i32()):
            name = r.d[r.p:r.p + 32].split(b'\0')[0].decode('latin-1'); r.p += 32
            secs = r.f32()
            n = r.i32()
            idx = list(struct.unpack_from('<%di' % n, r.d, r.p)); r.p += 4 * n
            anims.append((name, secs, idx))
    except Exception:
        pass
    return dict(positions=positions, mips=mips, width=width, height=height, frames=nframes,
                flags=flags, bits16=bits16, attach=attach, anims=anims,
                frame_positions=frame_positions)


if __name__ == '__main__':
    import sys
    sys.path.insert(0, __import__('os').path.dirname(__file__))
    from convert import Data
    d = Data(sys.argv[1])
    m = read_mdl(d.read(sys.argv[2]))
    mip = m['mips'][0]
    xs = [p[0] for p in m['positions']]; ys = [p[1] for p in m['positions']]; zs = [p[2] for p in m['positions']]
    print('verts', len(m['positions']), 'frames', m['frames'], 'mips', len(m['mips']), 'polys', len(mip['polygons']),
          'tex %dx%d' % (m['width'], m['height']), '16bit', m['bits16'])
    print('bbox', min(xs), max(xs), min(ys), max(ys), min(zs), max(zs))
    for s in mip['surfaces']:
        print('  surface', s['name'], 'transl', s['translucency'], 'flags %x' % s['flags'], 'color %08x' % s['color'])
