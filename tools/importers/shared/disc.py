"""Read ISO 9660 files from cooked images and raw Mode 1/Mode 2 Form 1 tracks."""
import os
from pathlib import Path
import struct


class Image:
    def __init__(self, path, sector_size=2352, offset=0, mode=1, *, joliet=False):
        if sector_size not in (2048, 2352) or offset < 0 or mode not in (1, 2):
            raise ValueError('Unsupported disc layout.')
        self.file = Path(path).open('rb')
        self.sector_size, self.offset, self.mode = sector_size, offset, mode
        self.length = os.fstat(self.file.fileno()).st_size
        self.encoding = 'ascii'
        self.namespace = 'ISO9660'
        try:
            pvd = self.read(16, 2048)
            if pvd[:7] != b'\x01CD001\x01':
                raise ValueError('The selected image does not contain a supported PC ISO 9660 disc.')
            if joliet:
                pvd = self._joliet_descriptor(pvd)
            self._label = pvd[40:72]
            self.root = struct.unpack_from('<I', pvd, 158)[0], struct.unpack_from('<I', pvd, 166)[0]
        except Exception:
            self.file.close()
            raise

    @property
    def label(self):
        return self._label.decode(self.encoding).strip()

    def _joliet_descriptor(self, primary):
        if struct.unpack_from('<H', primary, 128)[0] != 2048:
            raise ValueError('Unexpected logical block size')
        selected = primary
        for sector in range(17, 64):
            descriptor = self.read(sector, 2048)
            if descriptor[1:6] != b'CD001':
                raise ValueError('Invalid volume descriptor')
            if descriptor[0] == 255:
                break
            if descriptor[0] == 2 and descriptor[88:91] in (b'%/@', b'%/C', b'%/E'):
                selected = descriptor
                self.encoding = 'utf-16-be'
                self.namespace = 'Joliet'
        return selected

    def read(self, sector, size):
        if sector < 0 or size < 0 or size > self.length:
            raise ValueError('Invalid disc extent.')
        if self.sector_size == 2048:
            at = self.offset + sector * 2048
            if at + size > self.length:
                raise ValueError('Truncated disc image.')
            self.file.seek(at)
            data = self.file.read(size)
            if len(data) != size:
                raise ValueError('Short ISO read')
            return data
        result = bytearray()
        while len(result) < size:
            at = self.offset + sector * self.sector_size
            if at + self.sector_size > self.length:
                raise ValueError('Truncated disc image.')
            self.file.seek(at)
            raw = self.file.read(self.sector_size)
            if len(raw) != 2352 or raw[:12] != b'\x00' + b'\xff' * 10 + b'\x00' or raw[15] != self.mode:
                raise ValueError(f'Expected a Mode {self.mode} data sector.')
            if self.mode == 2 and (raw[16:20] != raw[20:24] or raw[18] & 32):
                raise ValueError('Expected a Mode 2 Form 1 file sector.')
            start = 24 if self.mode == 2 else 16
            raw = raw[start:start+2048]
            result.extend(raw)
            sector += 1
        return bytes(result[:size])

    def walk(self, sector, size, parent='', seen=None):
        seen = set() if seen is None else seen
        if sector in seen or len(seen) > 4096 or parent.count('/') > 32:
            raise ValueError('Invalid directory cycle or excessive nesting in image.')
        seen.add(sector)
        data = self.read(sector, size)
        pos = 0
        while pos < len(data):
            length = data[pos]
            if not length:
                pos = (pos // 2048 + 1) * 2048
                continue
            record = data[pos:pos + length]
            if len(record) < 34 or len(record) != length or 33 + record[32] > length:
                raise ValueError('Truncated directory record.')
            pos += length
            name = record[33:33 + record[32]]
            if name in (b'\0', b'\1'):
                continue
            name = name.decode(self.encoding).split(';')[0]
            if any(c in name for c in '/\\:') or name in ('.', '..'):
                raise ValueError('Unsafe image filename.')
            path = f'{parent}/{name}'.lstrip('/')
            extent, count = struct.unpack_from('<I', record, 2)[0], struct.unpack_from('<I', record, 10)[0]
            if record[25] & 128:
                raise ValueError('Multi-extent file unsupported')
            if record[25] & 2:
                yield from self.walk(extent, count, path, seen)
            else:
                yield dict(path=path, sector=extent, size=count)
