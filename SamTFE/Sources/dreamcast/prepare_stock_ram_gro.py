#!/usr/bin/env python3
"""Prepare a separate game archive with reduced Dreamcast loading overhead."""

from argparse import ArgumentParser
from copy import copy
from pathlib import Path
from shutil import copyfileobj
from struct import pack, unpack_from
from zipfile import ZIP_STORED, ZipFile


PROJECTILE = 'models/enemies/headman/projectile/texture.tex'
TOMB_FIRE02 = 'models/effects/heatmaps/fire02.tex'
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


def prepare(source, output, projectile, metropolis_assets=False, tomb_fire02=False,
            karnak_assets=False, karnak_combat_assets=False):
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
                    else:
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
                    elif (before.file_size, before.CRC) != (after.file_size, after.CRC):
                        raise ValueError(f'Archive entry changed: {before.filename}')
        except BaseException:
            if created:
                output.unlink(missing_ok=True)
            raise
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
    args = parser.parse_args()
    count = prepare(args.source, args.output, args.projectile_v4, args.metropolis_assets, args.tomb_fire02,
                    args.karnak_assets, args.karnak_combat_assets)
    print(f'Stored {count} NETRICSA textures in {args.output}')


if __name__ == '__main__':
    main()
