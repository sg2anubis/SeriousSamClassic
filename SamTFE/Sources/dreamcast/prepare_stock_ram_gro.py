#!/usr/bin/env python3
"""Prepare a separate game archive with reduced Dreamcast loading overhead."""

from argparse import ArgumentParser
from copy import copy
from pathlib import Path
import re
from shutil import copyfileobj
from struct import Struct, pack, pack_into, unpack_from
from subprocess import run
from tempfile import TemporaryDirectory
from zipfile import ZIP_STORED, ZipFile
from zlib import crc32

from adpcm_sounds import convert as adpcm_convert
from model_lod import MODEL_LOD_ENEMIES


PROJECTILE = 'models/enemies/headman/projectile/texture.tex'
TOMB_FIRE02 = 'models/effects/heatmaps/fire02.tex'
COMBAT_STORE_PREFIXES = ('models/effects/', 'models/weapons/', 'sounds/weapons/')
COMPRESSED_16BIT = 1 << 4
MODEL_TEXTURE_DIMENSIONS = re.compile(rb'STXW\x04\0\0\0....STXH\x04\0\0\0....', re.DOTALL)
METROPOLIS_ASSETS = {
    'data/messages/background/metropolisstart.txt',
    'textures/interface/crosshairs/crosshair1.tex',
    PROJECTILE,
}
KARNAK_ASSETS = {
    'models/effects/weapons/flare01/flare.mdl',
    'models/effects/weapons/flare01/flare.tex',
    'models/enemies/scorpman/sounds/death.wav',
    'models/enemies/scorpman/sounds/fire.wav',
    'models/enemies/scorpman/sounds/idle.wav',
    'models/enemies/scorpman/sounds/kick.wav',
    'models/enemies/scorpman/sounds/sight.wav',
    'models/enemies/scorpman/sounds/wound.wav',
    'models/weapons/hand.tex',
    'models/weapons/knife/knife.mdl',
    'models/weapons/knife/knifeitem.mdl',
    'models/weapons/knife/knifeitem.tex',
    'models/weapons/minigun/barrels.mdl',
    'models/weapons/minigun/barrels.tex',
    'models/weapons/minigun/body.mdl',
    'models/weapons/minigun/body.tex',
    'models/weapons/minigun/engine.mdl',
    'models/weapons/minigun/minigun.mdl',
    'models/weapons/minigun/minigunitem.mdl',
}
KARNAK_COMBAT_ASSETS = {
    'models/effects/explosionrocket/explosionrocket.mdl',
    'models/effects/explosionrocket/explosionrocket3d.mdl',
    'models/effects/explosionrocket/texture.tex',
    'models/effects/shockwave01/shockwave.mdl',
    'models/effects/shockwave01/textures/shockwave.tex',
    'models/weapons/grenadelauncher.amc',
    'models/weapons/grenadelauncher/body.mdl',
    'models/weapons/grenadelauncher/body.tex',
    'models/weapons/grenadelauncher/grenade/grenade.mdl',
    'models/weapons/grenadelauncher/grenade/grenade.tex',
    'models/weapons/grenadelauncher/grenadeback.mdl',
    'models/weapons/grenadelauncher/grenadelauncher.mdl',
    'models/weapons/grenadelauncher/grenadelauncheritem.mdl',
    'models/weapons/grenadelauncher/movingpipe.mdl',
    'models/weapons/grenadelauncher/movingpipe.tex',
    'models/weapons/grenadelauncher/sounds/_fire.wav',
    'models/weapons/grenadelauncher/sounds/bounce.wav',
}


def normalized(name):
    return name.replace('\\', '/').lower()


def current_projectile(data):
    expected = (0, 1024, 1024, 7, 7, 4, 10922, 9)
    if (len(data) < 48 or data[:12] != b'TVER\x03\0\0\0TDAT' or
            data[44:48] != b'FRMS' or unpack_from('<8I', data, 12) != expected):
        raise ValueError('Unrecognized Headman projectile texture layout')
    flags, width, height, fine, _, first, stride, frames = expected
    pixels = bytearray()
    for frame in range(frames):
        for pixel in unpack_from('<4096H', data, 48 + frame * stride):
            r = (pixel & 0xf800) >> 8
            g = (pixel & 0x07c0) >> 3
            b = (pixel & 0x003e) << 2
            pixels.extend((r | (r >> 5), g | (g >> 5), b | (b >> 5)))
    tail = data[48 + stride * frames:]
    if not tail.startswith(b'ANIMADAT'):
        raise ValueError('Unrecognized Headman projectile animation data')
    return (b'TVER' + pack('<I', 4) + b'TDAT' +
            pack('<6I', flags, width, height, fine, first, frames) +
            b'FRMS' + pixels + tail)


def preconvert_model_frames(data, normals, name):
    if len(data) < 44 or data[:8] != b'MDATV010':
        return None
    flags, = unpack_from('<I', data, 8)
    if not flags & COMPRESSED_16BIT:
        return None
    vertices, = unpack_from('<I', data, 20)
    frames, = unpack_from('<I', data, 32)
    frame_size, = unpack_from('<I', data, 40)
    frame_end = 44 + frame_size
    if (data[12:20] != b'IVTX\x04\0\0\0' or data[24:32] != b'IFRM\x04\0\0\0' or
            data[36:40] != b'AV17' or frame_size != vertices * frames * 8 or
            data[frame_end:frame_end + 4] != b'AFIN'):
        raise ValueError(f'Unrecognized 16-bit model frame layout: {name}')

    tail = bytearray(data[frame_end:])
    dimensions = list(MODEL_TEXTURE_DIMENSIONS.finditer(tail))
    if len(dimensions) != 1:
        raise ValueError(f'Cannot locate 16-bit model stretch: {name}')
    # Four bytes of shadow quality follow the dimensions, then three floats.
    stretch_at = dimensions[0].end() + 4
    stretch = unpack_from('<3f', tail, stretch_at)
    pack_into('<3f', tail, stretch_at, *(value * 256 for value in stretch))

    # Same signed coordinate shift and normal lookup as DCConvertFrameVertex.
    original = memoryview(data)[44:frame_end]
    converted = bytearray(frame_size // 2)
    converted[0::4] = original[1::8]
    converted[1::4] = original[3::8]
    converted[2::4] = original[5::8]
    converted[3::4] = bytes(normals[(heading >> 1) * 128 + (pitch >> 1)]
                            for heading, pitch in zip(original[6::8], original[7::8]))
    return (data[:8] + pack('<I', flags & ~COMPRESSED_16BIT) + data[12:36] +
            b'AFVX' + pack('<I', len(converted)) + converted + tail)


# Select stock Karnak brush materials from the shipped world, independently of
# file-name case and archive order. The trial targets Dreamcast.ini's area cap.
KARNAK_TEXTURE_PATH = re.compile(
    rb'Textures[\\/](?:Levels|Ages|Test[\\/]BetterQuality)[\\/][a-z0-9 _+()./\\-]+?\.tex',
    re.IGNORECASE,
)
STOCK_TEXTURE_AREA = 64 * 64
PVR_TEXTURE_FLAGS = 0xFE000000
NON_MATERIAL_TEXTURE_DIRS = (
    'textures/background/', 'textures/computer/', 'textures/detail/',
    'textures/effects/', 'textures/interface/', 'textures/stains/',
)


def read_native_texture_source(data):
    if data[:12] != b'TVER\x04\0\0\0TDAT' or data[36:40] != b'FRMS':
        return None
    flags, mex_w, mex_h, _, first, frames = unpack_from('<6I', data, 12)
    if flags & ~2 or first > 20 or frames != 1:
        return None
    width, height = mex_w >> first, mex_h >> first
    if any(n < 8 or n > 1024 or n & (n - 1) for n in (width, height)):
        return None
    end = 40 + width * height * 3
    # The selected stocks have one animation with one frame. Keep its exact
    # metadata and the original RGB frame for static or incompatible loads.
    if len(data) != end + 56 or data[end:end + 12] != b'ANIMADAT\x01\0\0\0':
        return None
    if data[-8:] != b'\x01\0\0\0\0\0\0\0':
        return None
    return width, height, end


def box_downsample(pixels, width, height):
    step = 1
    while width * height > STOCK_TEXTURE_AREA:
        width //= 2
        height //= 2
        step *= 2
    if step == 1:
        return pixels, width, height
    source_stride = width * step * 3
    output = bytearray(width * height * 3)
    samples = step * step
    for y in range(height):
        for x in range(width):
            start = (y * source_stride + x * 3) * step
            for channel in range(3):
                total = sum(sum(pixels[start + row * source_stride + channel:
                                       start + row * source_stride + channel + step * 3:3])
                            for row in range(step))
                output[(y * width + x) * 3 + channel] = (total + samples // 2) // samples
    return output, width, height


def sharpen_stock_texture(pixels, width, height):
    # FilterBitmap(-2): clamp edges, center 24, four neighbors -2,
    # normalization 16 and the engine's seven-unit rounding bias.
    result = bytearray(len(pixels))
    for y in range(height):
        for x in range(width):
            center = (y * width + x) * 3
            left = center - 3 if x else center
            right = center + 3 if x + 1 < width else center
            top = center - width * 3 if y else center
            bottom = center + width * 3 if y + 1 < height else center
            for c in range(3):
                neighbors = pixels[left+c] + pixels[right+c] + pixels[top+c] + pixels[bottom+c]
                result[center+c] = min(255, max(0, (24*pixels[center+c] - 2*neighbors + 7) // 16))
    return result


def encode_native_texture(data, source_info, mode, pvrtex):
    width, height, end = source_info
    pixels, width, height = box_downsample(data[40:end], width, height)
    pixels = sharpen_stock_texture(pixels, width, height)
    # Top-origin 24-bit TGA. pvrtex reads BGR on disk and emits PowerVR bytes.
    tga = bytearray(18 + len(pixels))
    pack_into('<BBB9xHHBB', tga, 0, 0, 0, 2, width, height, 24, 0x20)
    tga[18::3] = pixels[2::3]
    tga[19::3] = pixels[1::3]
    tga[20::3] = pixels[0::3]
    with TemporaryDirectory(prefix='sam-pvrtex-') as directory:
        image = Path(directory) / 'source.tga'
        texture = Path(directory) / 'native.tex'
        image.write_bytes(tga)
        options = ['-f', 'RGB565', '-c', '256'] if mode == 'vq' else ['-f', 'PAL8BPP']
        result = run([str(pvrtex), '-i', str(image), '-o', str(texture), *options],
                     capture_output=True, text=True, timeout=120)
        if result.returncode == 0xC0000135:
            raise ValueError('pvrtex could not start: a DLL it needs is missing (0xC0000135). '
                             "Put DreamSDK's mingw64\\bin / usr\\bin on PATH, or use make_disc.cmd, "
                             'which does that.')
        if result.returncode or not texture.exists():
            raise ValueError(f'pvrtex failed ({result.returncode}): {result.stdout} {result.stderr}')
        encoded = texture.read_bytes()
        kind = 1 if mode == 'vq' else 2
        flags = ((1 << 30) | (1 << 27)) if mode == 'vq' else (6 << 27)
        if (encoded[:4] != b'DTEX' or len(encoded) < 16 or
                unpack_from('<2H', encoded, 4) != (width, height)):
            raise ValueError('Unexpected pvrtex DTEX header')
        size = (2048 + (width * height) // 4 if mode == 'vq' else width * height)
        size = (size + 31) & ~31
        # Older Windows pvrtex builds open output using the CRT's text mode.
        # Reverse its newline expansion only if the declared binary size differs.
        if len(encoded) != 16 + size:
            encoded = encoded.replace(b'\r\n', b'\n')
        actual_flags, declared_size = unpack_from('<2I', encoded, 8)
        if actual_flags & PVR_TEXTURE_FLAGS != flags or len(encoded) != 16 + size or declared_size != size:
            raise ValueError('Unexpected pvrtex DTEX layout')
        payload = encoded[16:]
        if mode == 'palette':
            palette = texture.with_suffix('.tex.pal').read_bytes()
            # Palette count occupies the same little-endian header.
            colors, = unpack_from('<I', palette, 4)
            if len(palette) != 8 + 4 * colors:
                palette = palette.replace(b'\r\n', b'\n')
                colors, = unpack_from('<I', palette, 4)
            if palette[:4] != b'DPAL' or not 1 <= colors <= 256 or len(palette) != 8 + 4 * colors:
                raise ValueError('Unexpected pvrtex palette layout')
            bgra = palette[8:]
            rgba = bytearray(1024)
            rgba[0:4*colors:4] = bgra[2::4]
            rgba[1:4*colors:4] = bgra[1::4]
            rgba[2:4*colors:4] = bgra[0::4]
            rgba[3::4] = b'\xff' * 256
            payload = bytes(rgba) + payload
    # Keep the original pixel frame last so a native upload can close the
    # entry immediately, without inflating the fallback RGB frame.
    header = b'DCPV' + pack('<4I', width, height, kind, len(payload))
    return data[:36] + data[end:] + header + payload + data[36:end], size, width, height


def world_material_references(world):
    # CTFileName writes DFNM, then a length-prefixed filename. A world
    # dictionary uses the same representation when it writes its members.
    data = world.read_bytes()
    if world.suffix.lower() != '.wld' or data[:4] != b'BUIV' or data[8:12] != b'WRLD':
        raise ValueError(f'Expected a Serious Engine world file: {world}')
    names = set()
    for match in re.finditer(rb'DFNM', data):
        offset = match.end()
        if offset + 4 > len(data):
            continue
        size, = unpack_from('<I', data, offset)
        start = offset + 4
        if size < 14 or size > len(data) - start:
            continue
        if data[start:start + 9].lower() not in (b'textures/', b'textures\\'):
            continue
        raw = data[start:start + size]
        if b'\0' in raw:
            continue
        name = normalized(raw.decode('latin-1'))
        if name.endswith('.tex') and not name.startswith(NON_MATERIAL_TEXTURE_DIRS):
            names.add(name)
    return names


def select_native_textures(original, referenced):
    large, small = [], []
    for entry in original.infolist():
        name = normalized(entry.filename)
        if name not in referenced:
            continue
        data = original.read(entry)
        source = read_native_texture_source(data)
        if source is None:
            continue
        width, height, _ = source
        item = (width * height, name, entry, source)
        if min(width, height) >= 128:
            large.append(item)
        elif max(width, height) <= 64:
            small.append(item)
    return sorted(large, key=lambda item: (-item[0], item[1])), sorted(small)


def prepare_native_textures(original, worlds, pvrtex, legacy_karnak=False):
    encoded = {}
    for world in worlds:
        if legacy_karnak:
            if world.name.lower() != '12_karnak.wld':
                raise ValueError('Pass the stock 12_Karnak.wld for the Karnak texture trial')
            referenced = {normalized(path.decode('ascii')) for path in
                          KARNAK_TEXTURE_PATH.findall(world.read_bytes())}
        else:
            referenced = world_material_references(world)
        large, small = select_native_textures(original, referenced)
        if legacy_karnak and (len(large) < 20 or not 1 <= len(small) <= 4):
            raise ValueError(f'Expected 20 large opaque textures and 1–4 palette textures, '
                             f'got {len(large)} and {len(small)}')
        count = stock_bytes = native_bytes = palettes = 0
        for mode, items in [('vq', large[:20]), ('palette', small[:4])]:
            for _, name, entry, source in items:
                if entry not in encoded:
                    encoded[entry] = encode_native_texture(original.read(entry), source, mode, pvrtex)
                _, size, width, height = encoded[entry]
                print(f'{world.stem} {mode} {width}x{height}, {size} B native payload: {name}')
                count += 1
                stock_bytes += width * height * 2
                native_bytes += size
                palettes += mode == 'palette'
        print(f'{world.stem}: {count} textures, {stock_bytes - native_bytes} B base-level VRAM saved '
              f'({stock_bytes} B RGB565 -> {native_bytes} B native, {palettes} PAL8 palettes)')
    return {entry: result[0] for entry, result in encoded.items()}


SIZE = Struct("<I")
VERTEX = 52
BASE = 28
ZERO_DIRECTIONS = bytes(VERTEX - BASE)


def pack_sparse_model_bumps(data):
    if not data.startswith(b'MDAT'):
        return data, 0, 0
    result = bytearray()
    position = 0
    converted = saved = 0
    while (start := data.find(b"TXV2", position)) != -1:
        result.extend(data[position:start])
        position = start + 4
        if start < 4 or start + 8 > len(data):
            result.extend(b"TXV2")
            continue
        count = SIZE.unpack_from(data, start - 4)[0]
        size = SIZE.unpack_from(data, start + 4)[0]
        end = start + 8 + size
        if not count or size != count * VERTEX or end > len(data):
            result.extend(b"TXV2")
            continue
        vertices = [data[i:i + VERTEX] for i in range(start + 8, end, VERTEX)]
        bump = [(i, vertex[BASE:]) for i, vertex in enumerate(vertices)
                if vertex[BASE:] != ZERO_DIRECTIONS]
        if not bump or len(bump) * (4 + len(ZERO_DIRECTIONS)) * 100 >= size * 22:
            result.extend(data[start:end])
            position = end
            continue
        records = b"".join(SIZE.pack(i) + value for i, value in bump)
        bases = b"".join(vertex[:BASE] for vertex in vertices)
        # Reconstruct the old chunk byte for byte before replacing it.
        restored = [ZERO_DIRECTIONS] * count
        for offset in range(0, len(records), 4 + len(ZERO_DIRECTIONS)):
            i = SIZE.unpack_from(records, offset)[0]
            restored[i] = records[offset + 4:offset + 4 + len(ZERO_DIRECTIONS)]
        assert b"".join(bases[i * BASE:(i + 1) * BASE] + restored[i]
                        for i in range(count)) == data[start + 8:end]
        payload = SIZE.pack(len(bump)) + bases + records
        result.extend(b"TXVS" + SIZE.pack(len(payload)) + payload)
        position = end
        converted += 1
        saved += size - len(payload)
    result.extend(data[position:])
    return result, converted, saved


def share_weapon_model_frames(data):
    if (len(data) < 44 or data[:8] != b'MDATV010' or
            data[12:20] != b'IVTX\x04\0\0\0' or
            data[24:32] != b'IFRM\x04\0\0\0' or data[36:40] != b'AV17'):
        return data, 0, 0
    vertices = unpack_from('<I',data,20)[0]
    count = unpack_from('<I',data,32)[0]
    body_size = unpack_from('<I',data,40)[0]
    stride = vertices*8
    end = 44 + body_size
    if (not stride or not 1 < count < 65536 or body_size < 32768 or
            body_size != stride*count or end+4>len(data) or data[end:end+4]!=b'AFIN'):
        return data, 0, 0
    frame_ids = {}
    unique_frames = []
    indices = bytearray()
    for pos in range(44,end,stride):
        frame = bytes(data[pos:pos+stride])
        if frame not in frame_ids:
            frame_ids[frame] = len(unique_frames)
            unique_frames.append(frame)
        indices.extend(pack('<H',frame_ids[frame]))
    if len(unique_frames) == count:
        return data, 0, 0
    frame_bytes = b''.join(unique_frames)
    payload = pack('<I',len(unique_frames)) + indices + frame_bytes
    if len(payload) >= body_size:
        return data, 0, 0
    restored = bytearray()
    for i in range(count):
        index = unpack_from('<H',indices,i*2)[0]
        restored.extend(frame_bytes[index*stride:(index+1)*stride])
    assert restored == data[44:end]
    return data[:36] + b'AVD2' + pack('<I',len(payload)) + payload + data[end:], count-len(unique_frames), body_size-len(payload)


def prepare(source, output, projectile, metropolis_assets=False, tomb_fire02=False,
            karnak_assets=False, karnak_combat_assets=False, model_frames_8bit=False,
            karnak_world=None, pvrtex=None, adpcm_sounds=False, native_worlds=(),
            model_lod_library=None, model_lod_enemy="headman", sparse_model_bumps=False,
            store_combat_assets=False, share_weapon_frames=False):
    normals = None
    converted_models = {}
    if model_frames_8bit:
        normals = Path(__file__).with_name('model_normals_8bit.bin').read_bytes()
        if len(normals) != 128 * 128:
            raise ValueError('Invalid Dreamcast model normal lookup table')
    karnak_stored = set()
    if karnak_assets:
        karnak_stored.update(KARNAK_ASSETS)
    if karnak_combat_assets:
        karnak_stored.update(KARNAK_COMBAT_ASSETS)
    model_lod_path, bake_model = MODEL_LOD_ENEMIES[model_lod_enemy]
    with ZipFile(source) as original:
        entries = original.infolist()
        if model_lod_library is not None:
            models = [entry for entry in entries if normalized(entry.filename) == model_lod_path]
            if len(models) != 1:
                raise ValueError(f"Expected one {model_lod_enemy} body model in the input archive")
        if karnak_stored:
            missing = karnak_stored - {normalized(entry.filename) for entry in entries}
            if missing:
                raise ValueError(f'Missing Karnak assets: {", ".join(sorted(missing))}')
        matches = [entry for entry in entries if normalized(entry.filename) == PROJECTILE] if projectile else []
        if projectile and len(matches) != 1:
            raise ValueError('Expected one Headman projectile texture in the input archive')
        fire02 = None
        if tomb_fire02:
            fire02_matches = [entry for entry in entries if normalized(entry.filename) == TOMB_FIRE02]
            if len(fire02_matches) != 1:
                raise ValueError('Expected one Fire02.tex heat map in the input archive')
            fire02 = fire02_matches[0]
        changed = matches[0] if matches else None
        pixels = current_projectile(original.read(changed)) if changed else None
        worlds = (karnak_world,) if karnak_world else native_worlds
        textures = prepare_native_textures(original, worlds, pvrtex, bool(karnak_world))
        stored = 0
        adpcm_count = 0
        sparse_mips = sparse_bytes = 0
        shared_frames = shared_bytes = 0
        created = False
        try:
            with ZipFile(output, 'x') as result:
                created = True
                result.comment = original.comment
                for entry in entries:
                    info = copy(entry)
                    name = normalized(info.filename)
                    if name.startswith('textures/computer/') and name.endswith('.tex'):
                        info.compress_type = ZIP_STORED
                        stored += 1
                    if ((metropolis_assets and name in METROPOLIS_ASSETS) or entry is fire02 or
                            name in karnak_stored or
                            (store_combat_assets and name.startswith(COMBAT_STORE_PREFIXES))):
                        info.compress_type = ZIP_STORED
                    if entry is changed:
                        result.writestr(info, pixels)
                        continue
                    if entry in textures:
                        result.writestr(info, textures[entry])
                        continue
                    if adpcm_sounds and name.endswith('.wav'):
                        converted = adpcm_convert(original.read(entry))
                        if converted is not None:
                            result.writestr(info, converted)
                            converted_models[entry] = (len(converted), crc32(converted))
                            adpcm_count += 1
                            continue
                    if model_lod_library is not None and name == model_lod_path:
                        baked = bake_model(original.read(entry), model_lod_library)
                        if normals is not None:
                            converted = preconvert_model_frames(baked, normals, name)
                            if converted is not None:
                                baked = converted
                        if sparse_model_bumps:
                            baked, mips, saved = pack_sparse_model_bumps(baked)
                            sparse_mips += mips
                            sparse_bytes += saved
                        result.writestr(info, baked)
                        converted_models[entry] = (len(baked), crc32(baked))
                        continue
                    convert_frames = normals is not None and 'weapons' not in name
                    share_frames = share_weapon_frames and name.startswith('models/weapons/')
                    if name.endswith('.mdl') and (convert_frames or sparse_model_bumps or share_frames):
                        model = original.read(entry)
                        if convert_frames:
                            model = preconvert_model_frames(model, normals, name) or model
                        if sparse_model_bumps:
                            model, mips, saved = pack_sparse_model_bumps(model)
                            sparse_mips += mips
                            sparse_bytes += saved
                        if share_frames:
                            model, frames, saved = share_weapon_model_frames(model)
                            shared_frames += frames
                            shared_bytes += saved
                        result.writestr(info, model)
                        converted_models[entry] = (len(model), crc32(model))
                        continue
                    with original.open(entry) as src, result.open(info, 'w') as dst:
                        copyfileobj(src, dst)
            with ZipFile(output) as result:
                actual = result.infolist()
                if len(actual) != len(entries) or result.testzip() is not None:
                    raise ValueError('Output archive verification failed')
                for before, after in zip(entries, actual):
                    if before.filename != after.filename:
                        raise ValueError('Output archive changed entry order')
                    if before is fire02 and after.compress_type != ZIP_STORED:
                        raise ValueError('Fire02.tex was not stored uncompressed')
                    name = normalized(before.filename)
                    if ((name in karnak_stored or
                         (store_combat_assets and name.startswith(COMBAT_STORE_PREFIXES))) and
                            after.compress_type != ZIP_STORED):
                        raise ValueError(f'Combat asset was not stored uncompressed: {before.filename}')
                    if before is changed:
                        if result.read(after) != pixels:
                            raise ValueError('Projectile texture verification failed')
                    elif before in textures:
                        if result.read(after) != textures[before]:
                            raise ValueError(f'Native texture verification failed: {before.filename}')
                    elif (after.file_size, after.CRC) != converted_models.get(
                            before, (before.file_size, before.CRC)):
                        raise ValueError(f'Archive entry changed: {before.filename}')
        except BaseException:
            if created:
                output.unlink(missing_ok=True)
            raise
        if share_weapon_frames:
            print(f'Shared {shared_frames} exact weapon frames, saving {shared_bytes} decoded bytes')
        if sparse_model_bumps:
            print(f'Packed {sparse_mips} sparse model mips, saving {sparse_bytes} decoded bytes')
        if adpcm_sounds:
            print(f'Pre-encoded {adpcm_count} sounds to ADPCM in {output}')
        if model_frames_8bit:
            print(f'Preconverted {len(converted_models)} model frame arrays in {output}')
        return stored


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--projectile-v4', action='store_true', help='Enable streaming for the stock Headman projectile')
    parser.add_argument('--metropolis-assets', action='store_true',
                        help='Store the opening message, crosshair and Headman projectile used by Metropolis')
    parser.add_argument('--tomb-fire02', action='store_true',
                        help='Store the Fire02.tex heat map used by Tomb of Ramses without ZIP compression')
    parser.add_argument('--karnak-assets', action='store_true',
                        help='Store selected weapons and Scorpman assets used during Karnak without ZIP compression')
    parser.add_argument('--karnak-combat-assets', action='store_true',
                        help='Store the grenade launcher and rocket blast assets used in Karnak without ZIP compression')
    parser.add_argument('--model-frames-8bit', action='store_true',
                        help='Convert current-format non-weapon model frames to Dreamcast 8-bit data on disc')
    parser.add_argument('--model-lod', action='store_true',
                        help='Bake an experimental low-detail enemy body before packing')
    parser.add_argument('--model-lod-enemy', choices=MODEL_LOD_ENEMIES,
                        help='Enemy to bake with --model-lod (default: headman)')
    parser.add_argument('--meshoptimizer-library', type=Path,
                        help='Host meshoptimizer shared library for --model-lod')
    parser.add_argument('--sparse-model-bumps', action='store_true',
                        help='Store only nonzero bump directions in suitable model mips for Dreamcast')
    parser.add_argument('--store-combat-assets', action='store_true',
                        help='Store weapon models, combat effects and weapon sounds without ZIP compression')
    parser.add_argument('--share-weapon-frames', action='store_true',
                        help='Store byte-identical 16-bit weapon frames once for Dreamcast')
    native_group = parser.add_mutually_exclusive_group()
    native_group.add_argument('--karnak-textures', type=Path, metavar='12_KARNAK.WLD',
                              help='Bake an experimental PowerVR payload into selected Karnak world textures')
    native_group.add_argument('--native-textures', type=Path, nargs='+', metavar='LEVEL.WLD',
                              help='Bake native PowerVR payloads for one or more worlds')
    parser.add_argument('--adpcm-sounds', action='store_true',
                        help='Store WAV sounds already encoded to the AICA ADPCM the console would make')
    parser.add_argument('--pvrtex', type=Path, help='Path to the KallistiOS pvrtex executable')
    args = parser.parse_args()
    if bool(args.karnak_textures or args.native_textures) != bool(args.pvrtex):
        parser.error('--pvrtex requires --karnak-textures or --native-textures, and vice versa')
    if args.model_lod != bool(args.meshoptimizer_library):
        parser.error("--model-lod and --meshoptimizer-library must be used together")
    if args.model_lod_enemy and not args.model_lod:
        parser.error("--model-lod-enemy requires --model-lod")
    count = prepare(args.source, args.output, args.projectile_v4, args.metropolis_assets, args.tomb_fire02,
                    args.karnak_assets, args.karnak_combat_assets, args.model_frames_8bit,
                    args.karnak_textures, args.pvrtex.resolve() if args.pvrtex else None,
                    args.adpcm_sounds, args.native_textures or (),
                    args.meshoptimizer_library.resolve() if args.model_lod else None,
                    args.model_lod_enemy or "headman", args.sparse_model_bumps, args.store_combat_assets,
                    args.share_weapon_frames)
    print(f'Stored {count} NETRICSA textures in {args.output}')


if __name__ == '__main__':
    main()
