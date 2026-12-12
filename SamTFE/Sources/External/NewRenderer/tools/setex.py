"""Reader for Serious Engine 1 .tex textures (version 4 and 3).

Format from Engine/Graphics/Texture.cpp (GPL-2). Returns the first frame of
the largest mip as RGBA bytes. Effect textures (fire, water) return their
base texture, which is the static picture the effect starts from.
"""
import struct


def _mip_offset(w, h, levels):
    off = 0
    for _ in range(levels):
        off += w * h
        w = max(w >> 1, 1)
        h = max(h >> 1, 1)
    return off


def read_tex(data, load_base=None):
    p = 0

    def i32():
        nonlocal p
        v = struct.unpack_from('<i', data, p)[0]; p += 4; return v

    def cid():
        nonlocal p
        v = data[p:p + 4]; p += 4; return v

    if cid() != b'TVER':
        raise ValueError('not a texture')
    version = i32()
    info = {}
    while p + 4 <= len(data):
        c = cid()
        if c == b'TDAT':
            info['flags'] = i32() & 0xffffffff
            info['mex_w'] = i32()
            info['mex_h'] = i32()
            info['fine'] = i32()
            if version != 4:
                info['mips'] = i32()
            info['first'] = i32()
            if version != 4:
                info['frame_size'] = i32()
            info['frames'] = i32()
            info['w'] = info['mex_w'] >> info['first']
            info['h'] = info['mex_h'] >> info['first']
        elif c == b'FRMS':
            w, h = info['w'], info['h']
            alpha = bool(info['flags'] & 1)
            if version == 4:
                n = w * h * (4 if alpha else 3)
                raw = bytes(data[p:p + n]).ljust(n, b'\0')
                if alpha:
                    rgba = bytes(raw)
                else:
                    out = bytearray(w * h * 4)
                    out[0::4] = raw[0::3]
                    out[1::4] = raw[1::3]
                    out[2::4] = raw[2::3]
                    out[3::4] = b'\xff' * (w * h)
                    rgba = bytes(out)
            else:
                # version 3 keeps 16-bit texels, unpacked like the engine's
                # Convert(): RGBA4444 with an alpha channel, else RGB in the
                # top 15 bits (5:5:5) and opaque
                n = w * h
                raw = bytes(data[p:p + n * 2]).ljust(n * 2, b'\0')
                px = struct.unpack('<%dH' % n, raw)
                out = bytearray(n * 4)
                for i, u in enumerate(px):
                    if alpha:
                        r, g, b, a = (u & 0xF000) >> 8, (u & 0x0F00) >> 4, u & 0x00F0, (u & 0x000F) << 4
                        r |= r >> 4; g |= g >> 4; b |= b >> 4; a |= a >> 4
                    else:
                        r, g, b, a = (u & 0xF800) >> 8, (u & 0x07C0) >> 3, (u & 0x003E) << 2, 0xFF
                        r |= r >> 5; g |= g >> 5; b |= b >> 5
                    out[i * 4:i * 4 + 4] = bytes((r, g, b, a))
                rgba = bytes(out)
            return dict(w=w, h=h, rgba=rgba, alpha=alpha, frames=info['frames'],
                        mex_w=info['mex_w'], mex_h=info['mex_h'])
        elif c == b'ANIM':
            if data[p:p + 4] != b'ADAT':
                raise ValueError('bad ANIM chunk')
            p += 4
            n = i32()
            for _ in range(n):
                p += 32 + 4
                frames = i32()
                p += 4 * frames
        elif c == b'BAST':
            if data[p:p + 4] == b'DFNM':
                p += 4
            n = i32()
            base = data[p:p + n].decode('latin-1'); p += n
            if base and load_base:
                tex = load_base(base)
                if tex:
                    tex['effect'] = True
                    return tex
        elif c == b'FXDT':
            # effect without a usable base: give a flat placeholder
            return None
        elif c == b'DTLT':
            if data[p:p + 4] == b'DFNM':
                p += 4
            n = i32(); p += n
        elif c == b'DCPV':
            raise ValueError('prepared Dreamcast texture; use the PC data')
        else:
            break
    return None
