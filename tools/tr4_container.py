"""TR4 container and room inspection recovered from the supplied executable.

Evidence: LoadLevel 0x476470, LoadTextures 0x473f20, LoadRooms 0x4749c0,
room geometry preprocessing 0x471420. No external engine source is used.
"""
import hashlib
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class Reader:
    def __init__(self, data):
        self.data, self.pos = data, 0

    def take(self, size):
        if size < 0 or self.pos + size > len(self.data):
            raise ValueError(f'Read outside buffer at {self.pos}: {size}')
        result = self.data[self.pos:self.pos + size]
        self.pos += size
        return result

    def unpack(self, fmt):
        return struct.unpack('<' + fmt, self.take(struct.calcsize('<' + fmt)))

    def count(self, fmt='H'):
        value, = self.unpack(fmt)
        if value > 10000000:
            raise ValueError('Unreasonable count')
        return value


def container(path):
    r = Reader(path.read_bytes())
    magic, room_tiles, object_tiles, bump_tiles = r.unpack('I3H')
    if magic != 0x345254:
        raise ValueError('Unexpected TR4 signature')
    blocks, payloads = [], []
    for name in ('textures32', 'textures16', 'misc_textures32', 'level'):
        offset = r.pos
        unpacked, packed = r.unpack('II')
        if unpacked > 128 * 1024 * 1024:
            raise ValueError('Oversized decompression block')
        decoder = zlib.decompressobj()
        payload = decoder.decompress(r.take(packed), unpacked + 1)
        if len(payload) != unpacked or not decoder.eof or decoder.unused_data or decoder.unconsumed_tail:
            raise ValueError('Compressed block length or stream mismatch')
        payloads.append(payload)
        blocks.append(dict(name=name, offset=offset, packed=packed, unpacked=unpacked,
                           sha256=hashlib.sha256(payload).hexdigest()))
    total = room_tiles + object_tiles + bump_tiles
    if len(payloads[0]) != total * 256 * 256 * 4 or len(payloads[1]) != total * 256 * 256 * 2:
        raise ValueError('Texture page count mismatch')
    return dict(path=path.name, room_tiles=room_tiles, object_tiles=object_tiles, bump_tiles=bump_tiles,
                blocks=blocks, trailing_offset=r.pos, trailing_bytes=len(r.data)-r.pos), payloads


def geometry(data):
    r = Reader(data)
    vertices = [r.unpack('hhhHHH') for _ in range(r.count())]
    quads = [r.unpack('5H') for _ in range(r.count())]
    triangles = [r.unpack('4H') for _ in range(r.count())]
    for face in quads + triangles:
        if any(i >= len(vertices) for i in face[:-1]):
            raise ValueError('Room face references nonexistent vertex')
    return dict(vertices=vertices, quads=quads, triangles=triangles,
                unparsed_tail_bytes=len(data)-r.pos)


def rooms(data):
    r = Reader(data)
    unused = r.take(4)
    count = r.count()
    if count > 1024:
        raise ValueError('Room count exceeds executable limit')
    result = []
    for index in range(count):
        start = r.pos
        x, z, bottom, top = r.unpack('4i')
        mesh = r.take(r.count('I') * 2)
        portals = r.take(r.count() * 32)
        nz, nx = r.unpack('HH')
        sectors = r.take(nz * nx * 8)
        ambient, = r.unpack('I')
        lights = r.take(r.count() * 46)
        statics = r.take(r.count() * 20)
        alternate, flags, water, reverb, group = r.unpack('hHBBB')
        geo = geometry(mesh)
        room = dict(index=index, offset=start, end=r.pos, x=x, z=z, bottom=bottom, top=top,
                    nz=nz, nx=nx, ambient=ambient, alternate=alternate, flags=flags,
                    water=water, reverb=reverb, group=group, geometry=geo,
                    portal_rooms=[struct.unpack_from('<h', portals, p)[0] for p in range(0,len(portals),32)],
                    light_count=len(lights)//46, static_count=len(statics)//20)
        room['_raw'] = dict(mesh=mesh, portals=portals, sectors=sectors, lights=lights, statics=statics)
        result.append(room)
    floor_count = r.count('I')
    floor = r.take(floor_count * 2)
    for room in result:
        if any(i < 0 or i >= count for i in room['portal_rooms']):
            raise ValueError('Portal references nonexistent room')
        if room['alternate'] < -1 or room['alternate'] >= count:
            raise ValueError('Invalid alternate room')
    return result, floor, r.pos

