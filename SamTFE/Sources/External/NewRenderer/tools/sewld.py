"""Reader for Serious Engine 1 (TFE) .wld level files.

Written from the GPL-2 Serious Engine source in SeriousSamClassic
(Engine/World/WorldIO.cpp, Brushes/BrushIO.cpp, Entities/Entity.cpp, ...).
Reads brush geometry, texture names and mappings, shadow-map layers,
entity placements and properties. Nothing here is engine-specific to a
console: the output is plain Python data for the level converter.
"""
import math
import struct


class Stream:
    def __init__(self, data, name=''):
        self.d = data
        self.p = 0
        self.name = name
        self.dictionary = None      # list of filenames when dictionary is enabled

    def i32(self):
        v = struct.unpack_from('<i', self.d, self.p)[0]; self.p += 4; return v

    def u32(self):
        v = struct.unpack_from('<I', self.d, self.p)[0]; self.p += 4; return v

    def u8(self):
        v = self.d[self.p]; self.p += 1; return v

    def u16(self):
        v = struct.unpack_from('<H', self.d, self.p)[0]; self.p += 2; return v

    def f32(self):
        v = struct.unpack_from('<f', self.d, self.p)[0]; self.p += 4; return v

    def f64(self):
        v = struct.unpack_from('<d', self.d, self.p)[0]; self.p += 8; return v

    def floats(self, n):
        v = struct.unpack_from('<%df' % n, self.d, self.p); self.p += 4 * n; return v

    def doubles(self, n):
        v = struct.unpack_from('<%dd' % n, self.d, self.p); self.p += 8 * n; return v

    def ints(self, n):
        v = struct.unpack_from('<%di' % n, self.d, self.p); self.p += 4 * n; return v

    def raw(self, n):
        v = self.d[self.p:self.p + n]; self.p += n; return v

    def peek_id(self):
        return self.d[self.p:self.p + 4]

    def get_id(self):
        return self.raw(4)

    def expect(self, cid):
        got = self.get_id()
        if got != cid.encode():
            raise ValueError('%s: expected %s at %d, got %r' % (self.name, cid, self.p - 4, got))

    def string(self):
        n = self.i32()
        return self.raw(n).decode('latin-1')

    def filename(self):
        if self.dictionary is not None:
            return self.dictionary[self.i32()]
        self.expect('DFNM')
        return self.string()

    def placement(self):
        return self.floats(6)       # x y z, heading pitch banking (degrees)

    # filename dictionary: DPOS points at DICT ... DEND stored after the data
    def dictionary_begin(self):
        if self.peek_id() == b'DIMP':
            raise ValueError('imported dictionaries are not supported')
        if self.peek_id() != b'DPOS':
            return
        self.expect('DPOS')
        pos = self.i32()
        cont = self.p
        self.p = pos
        self.expect('DICT')
        n = self.i32()
        names = [self.filename() for _ in range(n)]
        self.expect('DEND')
        self.dict_end = self.p
        self.p = cont
        self.dictionary = names

    def dictionary_end(self):
        if self.dictionary is not None:
            self.p = self.dict_end
            self.dictionary = None


# ---------------------------------------------------------------- brushes

def read_texture_slot(s):
    name = s.filename()
    mapping = s.floats(6)   # UoS UoT VoS VoT UOffset VOffset
    scroll, blend, flags, dummy = s.u8(), s.u8(), s.u8(), s.u8()
    color = s.u32()
    return dict(name=name, mapping=mapping, scroll=scroll, blend=blend,
                flags=flags, color=color)


def read_shadow_map(s):
    cid = s.get_id()
    if cid == b'CTSM':
        raise ValueError('old shadow maps are not supported')
    if cid != b'LSHM':
        raise ValueError('bad shadow map chunk %r' % cid)
    sm = dict(flags=s.u32(), first_mip=s.i32(), off_x=s.i32(), off_y=s.i32(),
              width=s.i32(), height=s.i32(), layers=[], poly_u=0, poly_v=0)
    tag = s.peek_id()
    if tag == b'SHAL':
        s.expect('SHAL')
        s.i32()     # version
        sm['poly_u'], sm['poly_v'] = s.i32(), s.i32()
        for _ in range(s.i32()):
            flags = s.u32()
            bits = s.i32()
            mask = s.raw((bits + 7) // 8) if bits else None
            rect = s.ints(4)    # minU minV sizeU sizeV (pixels at first mip)
            sm['layers'].append(dict(flags=flags, mask=mask, rect=rect))
    elif tag == b'SHLA':
        s.expect('SHLA')
        sm['poly_u'], sm['poly_v'] = s.i32(), s.i32()
        for _ in range(s.i32()):
            flags = s.u32()
            size = s.i32()
            s.p += size
            rect = s.ints(4)
            sm['layers'].append(dict(flags=flags & ~1, mask=None, rect=rect))
    elif tag == b'SHLY':
        s.expect('SHLY')
        for _ in range(s.i32()):
            flags = s.u32()
            size = s.i32()
            if flags & 2:
                mask = s.raw(size) if size else None
                rect = s.ints(4)
                sm['layers'].append(dict(flags=flags, mask=mask, rect=rect))
            else:
                s.p += size
    return sm


def read_sector(s):
    version = 0
    if s.peek_id() == b'BSC ':
        s.expect('BSC ')
        version = s.i32()
    sec = {}
    sec['name'] = s.string() if version >= 1 else ''
    sec['color'] = s.u32()
    sec['ambient'] = s.u32()
    sec['flags'] = s.u32()
    if version >= 2:
        sec['flags2'] = s.u32()
    if version >= 3:
        sec['visflags'] = s.u32()
    s.expect('VTXs')
    n = s.i32()
    sec['vertices'] = [s.doubles(3) for _ in range(n)]
    s.expect('PLNs')
    n = s.i32()
    sec['planes'] = [s.doubles(4) for _ in range(n)]
    s.expect('EDGs')
    n = s.i32()
    sec['edges'] = [s.ints(2) for _ in range(n)]
    s.expect('BPOs')
    bpo_version = s.i32()
    if bpo_version < 3:
        raise ValueError('brush polygon version %d too old' % bpo_version)
    polys = []
    for _ in range(s.i32()):
        po = {'plane': s.i32()}
        po['color'] = s.u32()
        po['flags'] = s.u32()
        po['tex'] = [read_texture_slot(s) for _ in range(3)]
        props = s.raw(8)
        po['surface'], po['illum'], po['shadow_blend'], po['mirror'], \
            po['gradient'], cluster = struct.unpack_from('<BBBBBb', props)
        po['cluster'] = cluster
        n = s.i32()
        po['edges'] = list(s.ints(n))
        n = s.i32()
        po['tri_vertices'] = list(s.ints(n))
        n = s.i32()
        po['elements'] = list(s.ints(n))
        po['shadow'] = read_shadow_map(s)
        po['shadow_color'] = s.u32()
        polys.append(po)
    sec['polygons'] = polys
    if s.peek_id() == b'BSP0':
        s.expect('BSP0')
        s.i32()
        size = s.i32()
        s.p += size
        s.expect('BSPE')
    return sec


def read_brush(s):
    s.expect('BR3D')
    version = s.i32()
    mips = []
    for _ in range(s.i32()):
        max_dist = None
        if s.peek_id() == b'BRMP':
            s.expect('BRMP')
        max_dist = s.f32()
        sectors = [read_sector(s) for _ in range(s.i32())]
        mips.append(dict(max_distance=max_dist, sectors=sectors))
    s.expect('BREN')
    return dict(version=version, mips=mips)


def read_brush_archive(s):
    s.expect('BRAR')
    brushes = [read_brush(s) for _ in range(s.i32())]
    if s.peek_id() == b'PSLS':
        s.expect('PSLS')
        s.i32()
        size = s.i32()
        s.p += size
        s.expect('PSLE')
    s.expect('EOAR')
    return brushes


# ---------------------------------------------------------------- entities

EPT_SIZES = {1: 4, 2: 4, 3: 4, 4: 4, 6: 4, 7: 4, 9: 4, 10: 4, 11: 4, 12: 24, 13: 4,
             14: 12, 15: 12, 16: 16, 18: 24, 23: 16, 24: 36}


def read_anim_object(s):
    if s.peek_id() == b'ANOB':
        s.expect('ANOB')
        return dict(start=s.f32(), anim=s.i32(), last=s.i32(), flags=s.u32())
    return dict(start=s.f32(), anim=s.i32())


def read_texture_object(s):
    name = s.filename()
    read_anim_object(s)
    return name


def read_model_object(s):
    mo = {'model': s.filename()}
    mo['anim'] = read_anim_object(s)
    if s.peek_id() == b'MODT':
        s.expect('MODT')
        mo['blend'] = s.u32()
    mo['patch'] = s.u32()
    mo['stretch'] = s.floats(3)
    mo['colormask'] = s.u32()
    if s.peek_id() == b'MTEX':
        s.expect('MTEX')
        mo['textures'] = [read_texture_object(s) for _ in range(4)]
    else:
        mo['textures'] = [read_texture_object(s)]
    mo['attachments'] = []
    if s.peek_id() == b'ATCH':
        s.expect('ATCH')
        for _ in range(s.i32()):
            pos = s.i32()
            pl = s.placement()
            mo['attachments'].append((pos, pl, read_model_object(s)))
    return mo


def read_sound_object(s):
    name = s.filename()
    s.p += 4 * 2 + 4 * 7 + 4 * 3 + 2 * 2 + 4 * 3 + 4 * 4
    return name


def read_properties(s):
    s.expect('PRPS')
    props = {}
    for _ in range(s.i32()):
        idt = s.u32()
        pid, typ = idt >> 8, idt & 0xff
        if typ in EPT_SIZES:
            n = EPT_SIZES[typ]
            if typ in (3, 6):
                val = s.f32()
            elif typ == 14 or typ == 15:
                val = s.floats(3)
            elif typ == 18:
                val = s.floats(6)
            elif typ == 4:
                val = s.u32()
            elif n == 4:
                val = s.i32()
            else:
                val = s.raw(n)
        elif typ == 5:
            val = s.string()
        elif typ == 22:
            s.expect('DTRS')
            val = s.string()
        elif typ == 8:
            val = s.filename()
        elif typ == 20:
            # CTFileNameNoDep is stored as a plain string
            val = s.string()
        elif typ == 17:
            val = read_model_object(s)
        elif typ == 19:
            name = s.filename()
            val = (name, read_anim_object(s))
        elif typ == 21:
            val = read_sound_object(s)
        else:
            raise ValueError('unknown property type %d at %d' % (typ, s.p))
        props[pid] = (typ, val)
    return props


def read_entity(s, ent):
    if s.peek_id() == b'ENT4':
        s.expect('ENT4')
        ent['id'] = s.u32()
        s.i32()
        ent['render'], ent['physics'], ent['collision'], ent['spawn'], ent['flags'] = s.ints(5)
        ent['rotation'] = s.floats(9)
    elif s.peek_id() == b'ENT3':
        s.expect('ENT3')
        ent['render'], ent['physics'], ent['collision'], ent['spawn'], ent['flags'] = s.ints(5)
        ent['rotation'] = s.floats(9)
    else:
        raise ValueError('old entity format at %d' % s.p)
    rt = ent['render']
    if rt in (4, 8):            # RT_BRUSH, RT_FIELDBRUSH
        ent['brush'] = s.i32()
    elif rt == 11:              # RT_TERRAIN
        ent['terrain'] = s.i32()
    elif rt in (3, 5):          # RT_MODEL, RT_EDITORMODEL
        ent['model'] = read_model_object(s)
    elif rt in (9, 10):
        raise ValueError('SKA models are not supported')
    if s.peek_id() == b'PART':
        s.expect('PART')
        ent['parent'] = s.i32()
        ent['parent_placement'] = s.placement()
    ent['props'] = read_properties(s)
    if s.peek_id() == b'LIGH':
        s.expect('LIGH')
        ent['light_layers'] = [s.ints(5) for _ in range(s.i32())]


def read_world(data, name='world'):
    s = Stream(data, name)
    if s.peek_id() == b'BUIV':
        s.expect('BUIV')
        s.i32()
    s.expect('WRLD')
    world = {}
    # brushes
    if s.peek_id() == b'WLIF':
        s.expect('WLIF')
        if s.peek_id() == b'DTRS':
            s.expect('DTRS')
        world['name'] = s.string()
        world['spawn'] = s.u32()
        world['description'] = s.string()
    s.dictionary_begin()
    world['brushes'] = read_brush_archive(s)
    if s.peek_id() == b'TRAR':
        raise ValueError('terrains are not supported')
    s.dictionary_end()
    # state
    s.dictionary_begin()
    s.expect('WSTA')
    version = s.i32()
    world['state_version'] = version
    if s.peek_id() == b'WLIF':
        s.expect('WLIF')
        if s.peek_id() == b'DTRS':
            s.expect('DTRS')
        s.string(); s.u32(); s.string()
    world['background'] = s.u32()
    if s.peek_id() == b'NFID':
        s.expect('NFID')
        s.u32()
    s.expect('BGVW')
    world['background_viewer'] = s.i32()
    s.expect('BRDP')
    world['backdrop'] = [s.string() for _ in range(3)]
    s.floats(12)
    s.expect('BDRO')
    world['backdrop_object'] = s.string()
    s.expect('VWPS')
    world['focus'] = s.placement()
    s.f32()
    if s.peek_id() == b'TBPS':
        s.expect('TBPS')
        s.placement(); s.f32()
    by_id = False
    if s.peek_id() == b'ENTs':
        s.expect('ENTs')
    else:
        s.expect('ENs2')
        by_id = True
    n = s.i32()
    ents = []
    for _ in range(n):
        e = {}
        if by_id:
            e['file_id'] = s.u32()
        e['class'] = s.filename()
        e['placement'] = s.placement()
        ents.append(e)
    # Derived entity classes (live, rational, movable...) append their own
    # fields after the common part, and the saved size field is always zero.
    # Read the common part, then resynchronise on the next ENT4 chunk.
    world['entity_errors'] = 0
    for i, e in enumerate(ents):
        start = s.p
        if s.peek_id() != b'ENT4':
            raise ValueError('entity %d not at ENT4 (%d)' % (i, s.p))
        try:
            read_entity(s, e)
        except Exception as ex:
            e['error'] = str(ex)
            world['entity_errors'] += 1
        if i + 1 < len(ents):
            nxt = s.d.find(b'ENT4', max(s.p, start + 4) if 'error' not in e else start + 4)
            s.p = nxt
    world['entities'] = ents
    world['entities_by_id'] = by_id
    return world


# ---------------------------------------------------------------- math

def rotation_matrix(h, p, b):
    h, p, b = (math.radians(a) for a in (h, p, b))
    sh, ch, sp, cp, sb, cb = math.sin(h), math.cos(h), math.sin(p), math.cos(p), math.sin(b), math.cos(b)
    return ((ch * cb + sp * sh * sb, sp * sh * cb - ch * sb, cp * sh),
            (cp * sb, cp * cb, -sp),
            (sp * ch * sb - sh * cb, sp * ch * cb + sh * sb, cp * ch))


def mat_vec(m, v):
    return (m[0][0] * v[0] + m[0][1] * v[1] + m[0][2] * v[2],
            m[1][0] * v[0] + m[1][1] * v[1] + m[1][2] * v[2],
            m[2][0] * v[0] + m[2][1] * v[1] + m[2][2] * v[2])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def normalize(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)


def default_mapping(plane):
    """CMappingVectors::FromPlane: origin, U and V axes for a plane."""
    n = plane[:3]
    o = (n[0] * plane[3], n[1] * plane[3], n[2] * plane[3])
    if abs(n[1]) > 0.5:
        u = cross((1.0, 0.0, 0.0), n)
    else:
        u = cross((0.0, 1.0, 0.0), n)
    u = normalize(u)
    v = cross(u, n)
    return o, u, v


def texture_coords(mv, mapping, p):
    """Texture coordinates in metres (1024 mex = 1 m), as the renderer makes
    them: CMappingDefinition::MakeMappingVectors folds the offsets into the
    mapping origin, which subtracts them (GetTextureCoordinates, used by the
    editor, adds them instead)."""
    o, u_ax, v_ax = mv
    off = (p[0] - o[0], p[1] - o[1], p[2] - o[2])
    s = dot(u_ax, off)
    t = dot(v_ax, off)
    uos, uot, vos, vot, uoff, voff = mapping
    return s * uos + t * uot - uoff, s * vos + t * vot - voff
