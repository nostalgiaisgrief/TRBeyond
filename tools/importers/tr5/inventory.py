"""PC inventory descriptor table and per-level SCRIPT.DAT customisations."""
import struct

from importers.shared.executable import exe_data


def language_label(data, index):
    count = sum(struct.unpack_from('<3H', data))
    if not 0 <= index < count:
        raise ValueError('Invalid Chronicles string index')
    at = 12 + 2*count + struct.unpack_from('<H', data, 12+index*2)[0]
    return bytes(v ^ 165 for v in data[at:data.index(0, at)])


# PCTomb5 435508..435a0a maps puzzle/key/pickup commands to descriptor slots.
SLOTS = ((0x92, 0x99, 0xa3), (0x9e, 0xa5, 0x7f), (0xaa, 0xad, 0xa3),
         (0xae, 0xb0, 0xad), (0xb1, 0xc0, 0x8c), (0xc1, 0xd0, 0x64), (0xd1, 0xd8, 0x80))


def export_inventory(record, language, authority, path):
    definitions = [list(row) for row in struct.iter_unpack('<10h', exe_data(authority, 0x508e38, 2000))]
    grants, removals = [], []
    at = 0
    while at < len(record)-7:
        op = record[at]
        if op in (0xd9, 0xda):
            (grants if op == 0xd9 else removals).append(record[at+1])
            at += 3
        elif 0x92 <= op <= 0xd8:
            slot = next(((op+bias) & 255 for lo, hi, bias in SLOTS if lo <= op <= hi), None)
            if slot is None or slot >= len(definitions):
                raise ValueError(f'Invalid inventory slot for {op:#x}')
            name, *display = struct.unpack_from('<7h', record, at+1)
            definitions[slot][1:8] = [*display, name]
            at += 15
        elif op in (0x80, 0x84, 0x85, 0x8b, 0x90):
            at += 2
        elif op in (0x89, 0x8a):
            at += 5
        else:
            raise ValueError(f'Unknown Chronicles script command {op:#x}')
    if at != len(record)-7 or max(len(grants), len(removals)) > 100 or any(i >= 100 for i in grants+removals):
        raise ValueError('Invalid inventory script')
    with path.open('wb') as f:
        f.write(struct.pack('<4s4H100s100s', b'T5V1', record[-3], struct.unpack_from('<H',record,at+2)[0],
                            len(grants), len(removals), bytes(grants), bytes(removals)))
        for row in definitions:
            f.write(struct.pack('<10h', *row))
        for i in [row[7] for row in definitions] + [56, 57, 60, 61, 62]:
            label = language_label(language, i)
            if len(label) >= 64:
                raise ValueError('Chronicles item name exceeds cache record')
            f.write(label.ljust(64, bytes(1)))
        for frames in struct.iter_unpack('<h4b', exe_data(authority, 0x50857c, 24)):
            f.write(struct.pack('<5h', *frames))
        for i in range(4):
            f.write(exe_data(authority, 0x5085b0 + 38*i + 28, 2))
    return {row[0] for row in definitions}
