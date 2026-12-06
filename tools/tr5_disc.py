"""Read-only source inspection and reproducible ISO asset import for TR5."""
import argparse
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = '0c283efe3812277d47bafaec5afbb0fa32e20e0c8bdda68464d499d443a74d83'


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8')


class Disc:
    def __init__(self, path):
        self.file = path.open('rb')
        self.size = path.stat().st_size
        pvd = self.read(16, 2048)
        if pvd[:7] != b'\x01CD001\x01':
            raise ValueError('Expected ISO9660 primary volume descriptor')
        if struct.unpack_from('<H', pvd, 128)[0] != 2048:
            raise ValueError('Unexpected logical block size')
        self.encoding = 'ascii'
        self.namespace = 'ISO9660'
        for sector in range(17, 64):
            descriptor = self.read(sector, 2048)
            if descriptor[1:6] != b'CD001': raise ValueError('Invalid volume descriptor')
            if descriptor[0] == 255: break
            if descriptor[0] == 2 and descriptor[88:91] in (b'%/@', b'%/C', b'%/E'):
                pvd = descriptor
                self.encoding = 'utf-16-be'
                self.namespace = 'Joliet'
        self.label = pvd[40:72].decode(self.encoding).strip()
        self.root = struct.unpack_from('<I', pvd, 158)[0], struct.unpack_from('<I', pvd, 166)[0]

    def read(self, sector, size):
        offset = sector * 2048
        if offset < 0 or offset + size > self.size:
            raise ValueError('ISO extent out of bounds')
        self.file.seek(offset)
        data = self.file.read(size)
        if len(data) != size:
            raise ValueError('Short ISO read')
        return data

    def walk(self, sector, size, parent='', ancestors=()):
        if sector in ancestors:
            raise ValueError('Cyclic directory')
        data = self.read(sector, size)
        offset = 0
        while offset < len(data):
            length = data[offset]
            if not length:
                offset = (offset // 2048 + 1) * 2048
                continue
            record = data[offset:offset + length]
            if len(record) != length or length < 34:
                raise ValueError('Invalid ISO directory record')
            offset += length
            raw_name = record[33:33 + record[32]]
            if raw_name in (b'\0', b'\1'):
                continue
            name = raw_name.decode(self.encoding).split(';')[0]
            if name in ('.', '..') or any(c in name for c in '/\\:'):
                raise ValueError('Unsafe ISO filename')
            extent, count = struct.unpack_from('<I', record, 2)[0], struct.unpack_from('<I', record, 10)[0]
            path = parent + name
            if record[25] & 128:
                raise ValueError('Multi-extent file unsupported')
            if record[25] & 2:
                yield from self.walk(extent, count, path + '/', ancestors + (sector,))
            else:
                yield dict(path=path, sector=extent, size=count)

