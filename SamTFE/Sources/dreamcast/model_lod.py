"""Offline enemy mesh trials for the current TFE MDAT format."""

from dataclasses import dataclass
import struct

def word(value):
    return struct.pack("<I", value)

def chunk(tag, payload):
    return tag + word(len(payload)) + payload

class Reader:
    def __init__(self, data):
        self.data = data
        self.at = 0
    def take(self, size):
        if size < 0 or self.at + size > len(self.data):
            raise ValueError("truncated model")
        pos = self.at
        self.at += size
        return self.data[pos:self.at]
    def uint(self):
        return struct.unpack("<I",self.take(4))[0]
    def tag(self, tag):
        if self.take(4) != tag:
            raise ValueError(f"expected {tag!r} at {self.at-4}")
    def chunk(self, tag):
        self.tag(tag)
        return self.take(self.uint())
    def string(self):
        return self.take(self.uint())
    def indices(self):
        count = self.uint()
        return tuple(struct.unpack(f"<{count}I",self.take(4*count)))

@dataclass
class Polygon:
    corners: tuple
    material: tuple

@dataclass
class Surface:
    name: bytes
    settings: bytes
    faces: tuple
    vertices: tuple
    colors: bytes

@dataclass
class Mip:
    polygons: list
    texture_tag: bytes
    texture_vertices: list
    surfaces: list
    flags: int
    patches: list

def read_mip(r):
    count, = struct.unpack("<I", r.chunk(b"IPOL"))
    polys = []
    for _ in range(count):
        tag = r.take(4)
        if tag == b"MDP2":
            size = r.uint()
        elif tag == b"MDPL":
            size, = struct.unpack("<I",r.chunk(b"IMPV"))
        else:
            raise ValueError("unsupported polygon record")
        if not 3 <= size <= 256:
            raise ValueError("unsupported polygon arity")
        corners = tuple(struct.unpack("<2I",r.take(8)) for _ in range(size))
        mat = struct.unpack("<3I",r.take(12))
        if tag == b"MDPL": r.take(8)
        polys.append(Polygon(corners,mat))
    vertices = r.uint()
    tag = r.take(4)
    stride = {b"TXVT":28,b"TXV2":52}.get(tag)
    if not stride or r.uint() != vertices*stride:
        raise ValueError("unexpected texture vertex layout")
    texture_vertices = [r.take(stride) for _ in range(vertices)]
    surfaces = []
    for _ in range(r.uint()):
        name = r.string()
        settings = r.take(40)
        faces = r.indices()
        tv = r.indices()
        colors = r.take(28)
        surfaces.append(Surface(name,settings,faces,tv,colors))
    seen = set()
    for owner, surface in enumerate(surfaces):
        for polygon in surface.faces:
            if polygon in seen or polygon >= len(polys):
                raise ValueError("unexpected source polygon membership")
            seen.add(polygon)
            face = polys[polygon]
            # Legacy files can retain the old surface index after the authored
            # surface array was reordered. The renderer uses these face lists.
            polys[polygon] = Polygon(face.corners, (*face.material[:2], owner))
    if len(seen) != len(polys):
        raise ValueError("unassigned model polygons")
    flags = r.uint()
    patches = []
    for _ in range(r.uint()):
        occupied = r.uint()
        patches.append(r.chunk(b"OCPL") if occupied else b"")
        if len(patches[-1]) != occupied*4:
            raise ValueError("invalid polygon patch table")
    return Mip(polys, tag, texture_vertices, surfaces, flags, patches)

@dataclass
class Model:
    flags: int
    vertices: int
    frames: int
    frame_tag: bytes
    samples: bytes
    frame_info: bytes
    positions: bytes
    switch: bytes
    mips: list
    tail: bytes
    attachment_offset: int
    anchors: list

def read_model(data):
    r=Reader(data)
    r.tag(b"MDAT")
    r.tag(b"V010")
    flags=r.uint()
    vertices,=struct.unpack("<I",r.chunk(b"IVTX"))
    frames,=struct.unpack("<I",r.chunk(b"IFRM"))
    frame_tag=r.take(4)
    stride={b"AV17":8,b"AFVX":4}.get(frame_tag)
    if stride is None or r.uint()!=vertices*frames*stride:
        raise ValueError("unexpected animation vertex stream")
    samples=r.take(vertices*frames*stride)
    frame_info=r.chunk(b"AFIN")
    positions=r.chunk(b"AMMV")
    masks=r.chunk(b"AVMK")
    if len(positions)!=12*vertices or len(masks)!=4*vertices:
        raise ValueError("incorrect position or mask count")
    count,=struct.unpack("<I",r.chunk(b"IMIP"))
    switch=r.chunk(b"FMIP")
    if not 1<=count<=32 or len(switch)!=128:
        raise ValueError("incorrect mip count")
    mips=[read_mip(r) for _ in range(count)]
    tail=data[r.at:]
    if not tail.startswith(b"PTC2"):
        raise ValueError("unexpected patch table")
    # Locate the collision marker and corroborate it with the exact ICLN position.
    marker=tail.find(b"COLI")
    if marker<0 or tail.count(b"COLI")!=1:
        raise ValueError("ambiguous collision marker")
    anchors_count,=struct.unpack_from("<I",tail,marker+8)
    anchor_offset=marker+12
    color_offset=anchor_offset+36*anchors_count
    if tail[color_offset:color_offset+8] != b"ICLN\x04\0\0\0":
        raise ValueError("unsupported attachment layout")
    anchors=[struct.unpack_from("<3I",tail,anchor_offset+36*i) for i in range(anchors_count)]
    if any(v>=vertices for xyz in anchors for v in xyz):
        raise ValueError("attachment vertex out of range")
    return Model(flags, vertices, frames, frame_tag, samples, frame_info, positions,
                 switch, mips, tail, anchor_offset, anchors)

def simplify(mip, model, library, target):
    import ctypes as c
    from collections import defaultdict
    size=c.c_size_t
    u=c.c_uint
    f=c.c_float
    p_u=c.POINTER(u)
    p_f=c.POINTER(f)
    lib=c.CDLL(str(library))
    fn=lib.meshopt_simplifyWithAttributes
    fn.argtypes=[p_u,p_u,size,p_f,size,size,p_f,size,p_f,size,c.POINTER(c.c_ubyte),size,f,u,p_f]
    fn.restype=size
    model_points=list(struct.iter_unpack("<3f",model.positions))
    counts=defaultdict(set)
    for face in mip.polygons:
        for vert,tx in face.corners:
            uv=struct.unpack_from("<2i",mip.texture_vertices[tx],12)
            counts[vert].add((uv,face.material[2]))
    faces_by_mat=defaultdict(list)
    for face in mip.polygons:
        faces_by_mat[face.material].append(face)
    new_polys=[]
    total=len(mip.polygons)
    for material,faces in faces_by_mat.items():
        used=sorted({tx for face in faces for vert,tx in face.corners})
        ids={old:i for i,old in enumerate(used)}
        transform={}
        triangles=[]
        for face in faces:
            for vert,tx in face.corners:
                if tx in transform and transform[tx]!=vert:
                    raise ValueError("texture vertex has conflicting source positions")
                transform[tx]=vert
            for t in range(1,len(face.corners)-1):
                triangles.extend(ids[face.corners[i][1]] for i in (0,t,t+1))
        pts=(f*(3*len(used)))(*(x for tx in used for x in model_points[transform[tx]]))
        uv=(f*(2*len(used)))(*(x/16384.0 for tx in used for x in struct.unpack_from("<2i",mip.texture_vertices[tx],12)))
        lock=(c.c_ubyte*len(used))(*(int(len(counts[transform[tx]])>1) for tx in used))
        source=(u*len(triangles))(*triangles)
        target_indices=min(len(triangles),max(3,round(target*len(faces)/total)*3))
        out=(u*len(triangles))()
        result_error=f()
        out_count=fn(out,source,len(triangles),pts,len(used),12,uv,8,(f*2)(1,1),2,
                     lock,target_indices,0.075,1,c.byref(result_error))
        if out_count<3 or out_count%3 or any(i>=len(used) for i in out[:out_count]):
            raise ValueError("simplifier returned unusable surface")
        for at in range(0,out_count,3):
            corners=[(transform[used[i]],used[i]) for i in out[at:at+3]]
            if len({v for v,t in corners})!=3:
                raise ValueError("degenerate triangle in simplified surface")
            new_polys.append(Polygon(tuple(corners),material))
    return new_polys

def serialize_mip(mip, polygons, remap):
    used_tex = sorted({tx for polygon in polygons for _, tx in polygon.corners})
    tex_remap = {old: new for new, old in enumerate(used_tex)}
    faces_by_surface = [[] for _ in mip.surfaces]
    tex_by_surface = [set() for _ in mip.surfaces]
    transformed = {}
    out = bytearray(chunk(b"IPOL", word(len(polygons))))
    for index, polygon in enumerate(polygons):
        surface = polygon.material[2]
        if surface >= len(mip.surfaces):
            raise ValueError("polygon surface is out of range")
        faces_by_surface[surface].append(index)
        out.extend(b"MDP2" + word(len(polygon.corners)))
        for vertex, tex in polygon.corners:
            if transformed.setdefault(tex, vertex) != vertex:
                raise ValueError("texture vertex names multiple positions")
            out.extend(struct.pack("<2I", remap[vertex], tex_remap[tex]))
            tex_by_surface[surface].add(tex)
        out.extend(struct.pack("<3I", *polygon.material))
    tex_data = bytearray()
    for tex in used_tex:
        raw = mip.texture_vertices[tex]
        if struct.unpack_from("<I", raw, 24)[0] != transformed[tex]:
            raise ValueError("source polygon and texture vertex disagree")
        tex_data.extend(raw[:24] + word(remap[transformed[tex]]) + raw[28:])
    out.extend(word(len(used_tex)) + chunk(mip.texture_tag, tex_data))
    out.extend(word(len(mip.surfaces)))
    for surface, faces, used in zip(mip.surfaces, faces_by_surface, tex_by_surface):
        tex = [tex_remap[old] for old in surface.vertices if old in used]
        if len(tex) != len(used):
            raise ValueError("missing texture vertex in surface membership")
        out.extend(word(len(surface.name)) + surface.name + surface.settings)
        out.extend(word(len(faces)) + b"".join(map(word, faces)))
        out.extend(word(len(tex)) + b"".join(map(word, tex)))
        out.extend(surface.colors)
    if any(mip.patches):
        raise ValueError("cannot rebuild nonempty polygon patches")
    out.extend(word(mip.flags) + word(len(mip.patches)) + b"\0\0\0\0" * len(mip.patches))
    return bytes(out)

def write_single_mip(model, mip, polygons):
    drawn = {v for face in polygons for v, _ in face.corners}
    keep = sorted(drawn | {i for anchors in model.anchors for i in anchors})
    remap = {old: new for new, old in enumerate(keep)}
    stride = 8 if model.frame_tag == b"AV17" else 4
    frames = bytearray()
    for frame in range(model.frames):
        base = frame * model.vertices * stride
        for v in keep:
            off = base + v * stride
            frames.extend(model.samples[off:off+stride])
    tail = bytearray(model.tail)
    for i, anchor in enumerate(model.anchors):
        struct.pack_into("<3I", tail, model.attachment_offset+36*i, *(remap[v] for v in anchor))
    # Use the original coarsest mip's visibility threshold for the replacement.
    switches = bytearray(model.switch)
    switches[:4] = model.switch[(len(model.mips)-1)*4:len(model.mips)*4]
    return b"".join((
        b"MDATV010", word(model.flags),
        chunk(b"IVTX",word(len(keep))), chunk(b"IFRM",word(model.frames)),
        chunk(model.frame_tag,frames), chunk(b"AFIN",model.frame_info),
        chunk(b"AMMV",b"".join(model.positions[v*12:v*12+12] for v in keep)),
        chunk(b"AVMK",b"".join(word(int(v in drawn)) for v in keep)),
        chunk(b"IMIP",word(1)), chunk(b"FMIP",switches),
        serialize_mip(mip, polygons, remap), tail,
    ))

HEADMAN_MODEL = "models/enemies/headman/headman.mdl"

def bake_headman(data, library):
    model = read_model(data)
    # Restrict the trial to the known Headman mip table.
    if tuple(len(m.polygons) for m in model.mips) != (805, 711, 606, 342, 234, 102, 30):
        raise ValueError("unknown Headman source mip layout")
    # The 102-polygon mip has the boot, arm and neck outlines already authored.
    mip = model.mips[-2]
    polygons = simplify(mip, model, library, 80)
    if not 30 < len(polygons) < len(mip.polygons):
        raise ValueError("seam-locked Headman simplification produced no usable reduction")
    encoded = write_single_mip(model, mip, polygons)
    return encoded


def bake_kleer(data, library):
    model = read_model(data)
    if tuple(len(m.polygons) for m in model.mips) != (893, 767, 609, 484, 305, 123, 44):
        raise ValueError("unknown Kleer source mip layout")
    mip = model.mips[-2]
    polygons = simplify(mip, model, library, 80)
    if not 44 < len(polygons) < len(mip.polygons):
        raise ValueError("seam-locked Kleer simplification produced no usable reduction")
    return write_single_mip(model, mip, polygons)


MODEL_LOD_ENEMIES = {
    "headman": (HEADMAN_MODEL, bake_headman),
    "kleer": ("models/enemies/boneman/boneman.mdl", bake_kleer),
}
