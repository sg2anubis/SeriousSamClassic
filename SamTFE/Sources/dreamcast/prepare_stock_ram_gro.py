#!/usr/bin/env python3
"""Prepare a separate game archive with reduced Dreamcast loading overhead."""

from argparse import ArgumentParser
from copy import copy
from pathlib import Path
import re
from shutil import copyfileobj
from struct import pack, pack_into, unpack_from
from zipfile import ZIP_STORED, ZipFile
from zlib import crc32


PROJECTILE = 'models/enemies/headman/projectile/texture.tex'
TOMB_FIRE02 = 'models/effects/heatmaps/fire02.tex'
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


def prepare(source, output, projectile, metropolis_assets=False, tomb_fire02=False,
            karnak_assets=False, karnak_combat_assets=False, model_frames_8bit=False):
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
    with ZipFile(source) as original:
        entries = original.infolist()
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
        stored = 0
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
                            name in karnak_stored):
                        info.compress_type = ZIP_STORED
                    if entry is changed:
                        result.writestr(info, pixels)
                        continue
                    if normals is not None and name.endswith('.mdl') and 'weapons' not in name:
                        converted = preconvert_model_frames(original.read(entry), normals, name)
                        if converted is not None:
                            result.writestr(info, converted)
                            converted_models[entry] = (len(converted), crc32(converted))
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
                    if (normalized(before.filename) in karnak_stored and
                            after.compress_type != ZIP_STORED):
                        raise ValueError(f'Karnak asset was not stored uncompressed: {before.filename}')
                    if before is changed:
                        if result.read(after) != pixels:
                            raise ValueError('Projectile texture verification failed')
                    elif (after.file_size, after.CRC) != converted_models.get(
                            before, (before.file_size, before.CRC)):
                        raise ValueError(f'Archive entry changed: {before.filename}')
        except BaseException:
            if created:
                output.unlink(missing_ok=True)
            raise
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
    args = parser.parse_args()
    count = prepare(args.source, args.output, args.projectile_v4, args.metropolis_assets, args.tomb_fire02,
                    args.karnak_assets, args.karnak_combat_assets, args.model_frames_8bit)
    print(f'Stored {count} NETRICSA textures in {args.output}')


if __name__ == '__main__':
    main()
