"""Prepare Golden Mask's supplied PC data for development or the installer.

No executable, music or movies are imported. Gold uses its own sound-effects
bank with either base source, preserving the original level sample indices.
"""
import argparse
import hashlib
import json
from pathlib import Path
from tr2_math_tables import tables

LEVELS = ('TITLE', 'LEVEL1', 'LEVEL2', 'LEVEL3', 'LEVEL4', 'LEVEL5')
PICTURES = ('TITLE', 'LEGALG') + tuple(f'CREDIT{i:02}' for i in range(10))
FILES = ([f'DATA/{n}.TR2' for n in LEVELS] +
         [f'DATA/{n}.PCX' for n in PICTURES] +
         ['DATA/TOMBPC.DAT', 'DATA/MAIN.SFX', 'sine.bin', 'atan.bin'])


def prepare(source, destination):
    source, destination = Path(source), Path(destination)
    entries = {p.name.upper(): p for p in source.iterdir() if p.is_file()}
    assets = {}
    for relative in FILES:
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
    records = []
    for relative, data in assets.items():
        path = destination/relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        records.append(dict(path=relative, size=len(data), sha256=hashlib.sha256(data).hexdigest()))
    (destination/'import-manifest.json').write_text(json.dumps(dict(
        format=1, game='TR2', edition='GM', files=records), indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    prepare(args.source, args.destination)
