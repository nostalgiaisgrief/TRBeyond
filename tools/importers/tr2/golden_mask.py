"""Prepare Golden Mask's supplied PC data for development or the installer.

No executable, music or movies are imported. Gold uses its own sound-effects
bank with either base source, preserving the original level sample indices.
"""
import argparse
from pathlib import Path
from importers.shared.staging import publish_assets, staging
from importers.shared.manifest import check_cancel, inventory
from .math_tables import tables

LEVELS = ('TITLE', 'LEVEL1', 'LEVEL2', 'LEVEL3', 'LEVEL4', 'LEVEL5')
PICTURES = ('TITLE', 'LEGALG') + tuple(f'CREDIT{i:02}' for i in range(10))
FILES = ([f'DATA/{n}.TR2' for n in LEVELS] +
         [f'DATA/{n}.PCX' for n in PICTURES] +
         ['DATA/TOMBPC.DAT', 'DATA/MAIN.SFX', 'sine.bin', 'atan.bin'])


def prepare(source, destination, cancel=None):
    source, destination = Path(source), Path(destination)
    entries = {p.name.upper(): p for p in source.iterdir() if p.is_file()}
    assets = {}
    for relative in FILES:
        check_cancel(cancel)
        name = Path(relative).name
        if name in ('sine.bin', 'atan.bin'):
            assets[relative] = tables()[name]
        else:
            if name not in entries:
                raise ValueError(f'Missing Golden Mask asset: {name}')
            data = entries[name].read_bytes()
            if name.endswith('.TR2'):
                if data[:4] != b'\x2d\0\0\0':
                    raise ValueError(f'Not a PC TR2 level: {name}')
                # Explicit campaign identity, independent of filenames/source.
                data += b'TR2GOLD1'
            assets[relative] = data
    with staging(destination) as stage:
        for relative, data in assets.items():
            check_cancel(cancel)
            path = stage/relative
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        publish_assets(stage, destination, dict(format=1, edition='GM',
                       files=inventory(stage, cancel)), 'TR2', 'PC', cancel=cancel)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    prepare(args.source, args.destination)
