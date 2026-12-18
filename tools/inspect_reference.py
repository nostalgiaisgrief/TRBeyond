"""Inventory an original raw Mode 1 CD and executable; no third-party code.

Run with Python 3. Reads source files only. Extracted assets remain private.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from importers.shared.disc import Image


def u32(data, offset):
    return struct.unpack_from('<I', data, offset)[0]


class Disc(Image):
    """Legacy raw Mode 1 inspection interface."""
    volume = Image.label


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--install', type=Path, required=True)
    parser.add_argument('--bin', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--assets', type=Path, required=True)
    args = parser.parse_args()
    exe = (args.install / 'TOMB.EXE').read_bytes()
    le = u32(exe, 60)
    if exe[:2] != b'MZ' or exe[le:le + 2] != b'LE':
        raise ValueError('Expected MZ/LE executable')
    objects = []
    table = le + u32(exe, le + 0x40)
    for i in range(u32(exe, le + 0x44)):
        size, base, flags, first_page, pages, reserved = struct.unpack_from('<6I', exe, table + i * 24)
        objects.append(dict(number=i + 1, virtual_size=size, base=base,
                            flags=flags, first_page=first_page, pages=pages))
    disc = Disc(args.bin)
    files = list(disc.walk(*disc.root))
    extracted = []
    args.assets.mkdir(parents=True, exist_ok=True)
    for entry in files:
        if entry['path'].upper() in ('DATA/GYM.PHD', 'DATA/LEVEL1.PHD', 'DATA/TITLE.PHD'):
            content = disc.read(entry['sector'], entry['size'])
            dest = args.assets / entry['path']
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(content)
            extracted.append(dict(**entry, sha256=hashlib.sha256(content).hexdigest(),
                                  first_u32=u32(content, 0)))
    report = dict(install=str(args.install), cd_image=str(args.bin),
                  exe_sha256=hashlib.sha256(exe).hexdigest(), exe_size=len(exe),
                  le_offset=le, entry_object=u32(exe, le + 0x18),
                  entry_offset=u32(exe, le + 0x1c), objects=objects,
                  cd_volume=disc.volume, files=files, extracted=extracted)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(json.dumps({k: v for k, v in report.items() if k != 'files'}, indent=2))
    print(f'CD contains {len(files)} files; inventory saved to {args.out}')


if __name__ == '__main__':
    main()
