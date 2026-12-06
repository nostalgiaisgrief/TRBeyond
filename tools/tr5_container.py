"""TR5 asset inspection derived from the patched root executable.

Container: 0x4a6b30; rooms: 0x4916c0; room relocation: 0x4917d0.
The TR4 container is not interchangeable: TR5 stores raw room chunks.
"""
import hashlib
import json
import math
import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

class Reader:
    def __init__(self, data): self.data, self.pos = data, 0
    def take(self, size):
        if size < 0 or self.pos + size > len(self.data):
            raise ValueError(f'Out-of-bounds read at {self.pos}: {size}')
        result = self.data[self.pos:self.pos+size]
        self.pos += size
        return result
    def count(self, fmt='H'):
        value,=self.unpack(fmt)
        if value>10000000: raise ValueError('Unreasonable count')
        return value
    def unpack(self, fmt): return struct.unpack('<'+fmt, self.take(struct.calcsize('<'+fmt)))

def container(path):
    r = Reader(path.read_bytes())
    magic, room_tiles, object_tiles, bump_tiles = r.unpack('I3H')
    if magic != 0x345254: raise ValueError('Unexpected level signature')
    blocks, payloads = [], []
    for name in ('textures32','textures16','misc_textures32'):
        offset = r.pos
        unpacked, packed = r.unpack('II')
        if unpacked > 128*1024*1024: raise ValueError('Oversized texture block')
        decoder = zlib.decompressobj()
        payload = decoder.decompress(r.take(packed), unpacked+1)
        if len(payload) != unpacked or not decoder.eof or decoder.unused_data or decoder.unconsumed_tail:
            raise ValueError('Invalid texture stream')
        blocks.append(dict(name=name,offset=offset,packed=packed,unpacked=unpacked,sha256=hashlib.sha256(payload).hexdigest()))
        payloads.append(payload)
    total = room_tiles+object_tiles+bump_tiles
    if len(payloads[0]) != total*262144 or len(payloads[1]) != total*131072:
        raise ValueError('Texture page count mismatch')
    metadata = r.take(32)
    size1, size2 = r.unpack('II')
    if size1 != size2: raise ValueError('Unverified level size variant')
    level_offset = r.pos
    payloads.append(r.take(size1))
    return dict(path=path.name,room_tiles=room_tiles,object_tiles=object_tiles,bump_tiles=bump_tiles,
                blocks=blocks,metadata=metadata.hex(),level_offset=level_offset,level_bytes=size1,
                trailing_offset=r.pos,trailing_bytes=len(r.data)-r.pos), payloads

def rooms(data):
    r = Reader(data)
    unused, count = r.unpack('II')
    if count > 4096: raise ValueError('Unreasonable room count')
    result = []
    for index in range(count):
        offset = r.pos
        marker, size = r.unpack('4sI')
        if marker != b'XELA' or size < 208: raise ValueError('Invalid room chunk')
        raw = r.take(size)
        def at(fmt, offset): return struct.unpack_from('<'+fmt,raw,offset)
        def span(offset, length):
            start=208+offset
            if start<208 or start+length>len(raw): raise ValueError('Invalid room-relative span')
            return raw[start:start+length]
        x,y,z,bottom,top = at('5i',0x14)
        nz,nx = at('2H',0x28)
        sector_offset, = at('I',8)
        sectors = span(sector_offset,nx*nz*8)
        portal_offset, = at('I',4)
        portal_count = 0 if portal_offset & 1 else struct.unpack('<H',span(portal_offset,2))[0]
        portals = b'' if not portal_count else span(portal_offset+2,portal_count*32)
        layer_count,layer_offset,vertex_offset,face_offset = at('4I',0xa8)
        if layer_count>4096: raise ValueError('Unreasonable layer count')
        layers,vertices,quads,triangles = [],[],[],[]
        for layer_index in range(layer_count):
            layer = span(layer_offset+layer_index*56,56)
            nv,_,_,nq,nt = struct.unpack_from('<5H',layer)
            vertex_data = span(vertex_offset,nv*28)
            verts = list(struct.iter_unpack('<6fI',vertex_data))
            if any(not math.isfinite(v) for row in verts for v in row[:6]): raise ValueError('Nonfinite vertex')
            faces = Reader(span(face_offset,nq*12+nt*10))
            qs=[faces.unpack('6H') for _ in range(nq)]
            ts=[faces.unpack('5H') for _ in range(nt)]
            if any(v>=nv for f in qs for v in f[:4]) or any(v>=nv for f in ts for v in f[:3]):
                raise ValueError('Invalid layer-local vertex index')
            base=len(vertices)
            quads.extend(tuple(v+base for v in f[:4])+f[4:] for f in qs)
            triangles.extend(tuple(v+base for v in f[:3])+f[3:] for f in ts)
            vertices.extend(verts)
            layers.append(dict(vertices=nv,quads=nq,triangles=nt,vertex_offset=vertex_offset,face_offset=face_offset))
            vertex_offset+=nv*28
            face_offset+=nq*12+nt*10
        portal_rooms=[struct.unpack_from('<h',portals,i)[0] for i in range(0,len(portals),32)]
        if any(i<0 or i>=count for i in portal_rooms): raise ValueError('Invalid portal destination')
        result.append(dict(index=index,offset=offset,end=r.pos,size=size,x=x,y=y,z=z,bottom=bottom,top=top,
                           nx=nx,nz=nz,portal_rooms=portal_rooms,layers=layers,vertices=vertices,quads=quads,
                           triangles=triangles,_raw=raw,_sectors=sectors))
    floor_words,=r.unpack('I')
    floor=r.take(floor_words*2)
    return result,floor,r.pos
