"""Make a hosted-mode file (DCH1) from a packed level (.dcl).

    py -3 make_hosted.py <level.dcl> <out.dch>

Hosted mode draws only the static world inside another engine (the Serious
Engine port), which draws models, movers and effects itself. The file keeps
what core/rw_scene.c rw_hosted_load() reads:

    "DCH1", start placement (6 floats), background viewer (3 floats),
    ntextures, npages, nclusters, rest_bytes (u32 each)
    texture & lightmap page blobs as in the .dcl (size word, then blob, the
    blob 32-byte aligned in the file); textures no world or background batch
    uses are left out as a zero size word
    padding to 32, then rest_bytes: the clusters exactly as in the .dcl,
    followed by the PVS2 block (or "NOPV" when packed with PVS_SKIP)
    optional, after rest_bytes: the SEC1 block of <level.dcl>.sec (packed
    with --sectors): the engine sector of each cluster, so the host's
    sector visibility picks the clusters; padded to 4

Prop and mover clusters stay (the visibility sets index every cluster) but
are not drawn in hosted mode.
"""
import os
import struct
import sys


def main():
    d = open(sys.argv[1], 'rb').read()
    assert d[:4] == b'DCL4'
    start_bg = d[4:40]
    p = 40
    nt, npg, ncl = struct.unpack_from('<3I', d, p)
    p += 12
    blobs = []
    for i in range(nt + npg):
        while (p + 4) % 32:
            p += 1
        size = struct.unpack_from('<I', d, p)[0] & 0x3fffffff
        blobs.append(d[p:p + 4 + size])
        p += 4 + size
    while p % 32:
        p += 1

    c0 = p
    used, layers = set(), {}
    for c in range(ncl):
        layer, nb = struct.unpack_from('<2I', d, p + 24)
        p += 32
        for b in range(nb):
            tex, page, d1, d2 = struct.unpack_from('<hhhh', d, p + 2)
            ns, nv = struct.unpack_from('<2I', d, p + 12)
            p += 60 + ns
            while (p - c0) % 4:
                p += 1
            p += nv * 48
            if layer < 2:
                used.update(t for t in (tex, d1, d2) if t >= 0)
                if page >= 0:
                    used.add(nt + page)
        layers[layer] = layers.get(layer, 0) + 1
    clusters = d[c0:p]
    pvs_at = d.find(b'PVS2', p)
    if pvs_at < 0:
        assert d.endswith(b'NOPV'), 'no PVS2 block'
        pvs_at = len(d) - 4
    pvs = d[pvs_at:]
    rest = clusters + pvs

    out = bytearray(b'DCH1' + start_bg + struct.pack('<4I', nt, npg, ncl, len(rest)))
    kept = 0
    for i, blob in enumerate(blobs):
        while (len(out) + 4) % 32:
            out.append(0)
        if i in used:
            out += blob
            kept += len(blob) - 4
        else:
            out += struct.pack('<I', 0)
    while len(out) % 32:
        out.append(0)
    out += rest
    sec_path = sys.argv[1] + '.sec'
    if os.path.exists(sec_path):
        sec = open(sec_path, 'rb').read()
        assert sec[:4] == b'SEC1' and struct.unpack_from('<I', sec, 8)[0] == ncl, 'stale ' + sec_path
        while len(out) % 4:
            out.append(0)
        out += sec
    open(sys.argv[2], 'wb').write(out)
    print('%s: %d of %d textures/pages kept (%d bytes), clusters %d bytes, pvs %d bytes, file %d bytes'
          % (sys.argv[2], len(used), nt + npg, kept, len(clusters), len(pvs), len(out)))


if __name__ == '__main__':
    main()
