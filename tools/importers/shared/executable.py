"""Read constants from the original Windows executables."""
import struct


def exe_data(raw, address, length):
    """Map a virtual address in a PE32 image to file-backed data only."""
    if len(raw) < 64 or length < 0:
        raise ValueError('Invalid executable read')
    pe = struct.unpack_from('<I', raw, 60)[0]
    if pe + 56 > len(raw) or raw[pe:pe+4] != b'PE\0\0':
        raise ValueError('Invalid PE header')
    count = struct.unpack_from('<H', raw, pe + 6)[0]
    optional = struct.unpack_from('<H', raw, pe + 20)[0]
    if (optional < 32 or pe + 24 + optional + count * 40 > len(raw) or
            struct.unpack_from('<H', raw, pe + 24)[0] != 0x10b):
        raise ValueError('Invalid PE32 section table')
    base = struct.unpack_from('<I', raw, pe + 52)[0]
    for i in range(count):
        at = pe + 24 + optional + i * 40
        _, rva, size, offset = struct.unpack_from('<4I', raw, at + 8)
        delta = address - base - rva
        if 0 <= delta and delta + length <= size and offset + delta + length <= len(raw):
            return raw[offset + delta:offset + delta + length]
    raise ValueError('Executable address outside file-backed sections')
