"""Read TR3's PS1 authored assets without borrowing PC level data.

Layout verified against SLUS_006.91 loader 6880c..6a0e8. In particular room
textures are 48-byte records, separate from the 16-byte object texture table.
"""
import struct
from pathlib import Path
from importers.shared.ps1.adpcm import adpcm
from importers.shared.ps1.binary import PSReader, counted, pack
from importers.shared.ps1.textures import Atlas


def read_level(source):
    r = PSReader(Path(source).read_bytes())
    result = {'version': r.number(4), 'sample_offsets': r.block(4)}
    if result['version'] != 0xffffffc8:
        raise ValueError('Unsupported TR3 PS1 level version')
    result['samples'] = r.block(1) if result['sample_offsets'] else b''
    result['modules'] = []
    for _ in range(13):
        code = r.block(1)
        result['modules'].append((code, r.block(1) if code else b''))
    rooms = []
    for _ in range(r.number(2)):
        room = {'position': r.take(16), 'mesh': r.block(2), 'portals': r.block(32, True)}
        room['nz'], room['nx'] = r.read('HH')
        room['sectors'] = r.take(room['nz'] * room['nx'], 8)
        room['ambient'] = r.take(4)
        room['lights'] = r.block(24, True)
        room['statics'] = r.block(20, True)
        room['tail'] = r.take(7)
        rooms.append(room)
    result['rooms'] = rooms
    result['floors'] = r.block(2)
    result['sound_lookup'] = r.take(0x2d9, 2)
    result['sound_aux'] = r.block(1)
    result['sound_aux_details'] = r.block(8)
    for name, width in [('mesh', 2), ('mesh_offsets', 4), ('animations', 32),
                        ('changes', 6), ('ranges', 8), ('commands', 2), ('trees', 4),
                        ('frames', 2), ('models', 20), ('statics', 32), ('pages', 32768)]:
        result[name] = r.block(width)
    nc = r.number(4)
    result['cluts'] = r.take(nc, 32)
    result['water_cluts'] = r.take(nc, 32)
    for name, width in [('textures', 16), ('sprites', 16), ('sequences', 8),
                        ('cameras', 16), ('sounds', 16), ('boxes', 8), ('overlaps', 2)]:
        result[name] = r.block(width)
    result['zones'] = r.take(len(result['boxes']) // 8, 20)
    result['animated'] = r.block(2)
    result['items'] = r.block(24)
    result['room_texture_flags'] = r.take(4)
    result['room_textures'] = r.block(48)
    result['sound_map'] = r.take(370, 2)
    result['sound_details'] = r.block(8)
    result['sample_count'] = r.number(4)
    result['cinematic'] = r.block(16, True)
    result['demo'] = r.block(1)
    if r.at != len(r.data):
        raise ValueError(f'{source}: unparsed PS1 data at {r.at}')
    return result


def mesh_geometry(data, compact=False):
    """Expand GPU-packed faces (8c06c/8c210/8c328; sky 8b180)."""
    r = PSReader(data)
    if compact:
        n, nq = r.read('HH')
        header = bytes(10)
        nt = 0
        verts = [r.read('hhhH') for _ in range(n)]
        normals = pack('h', -n) + bytes(n * 2)
    else:
        x, y, z, radius, flags = r.read('hhhHI')
        n = flags & 255
        if not n:
            raise ValueError('Empty PS1 mesh')
        header = pack('hhhI', x, y, z, radius & 0x1fff)
        verts = [r.read('hhhH') for _ in range(n)]
        if flags & 0x8000:
            normals = pack('h', -n) + b''.join(pack('H', v[3]) for v in verts)
        else:
            normals = pack('h', n)
            for _ in range(n):
                normals += r.take(6)
                r.take(2)
        r.at = 12 + (flags >> 16)
        nt, nq = r.read('HH')
    tri, quad = bytearray(), bytearray()
    for i in range(nt):
        if i % 4 == 0:
            textures = r.number(4)
        face = r.number(4)
        tex = ((textures >> (8 * (i % 4))) & 255) | ((face >> 16) & 0xff00)
        indices = [(face >> (8 * j)) & 255 for j in range(3)]
        if max(indices) >= n:
            raise ValueError('Invalid packed mesh triangle')
        tri += pack('4H', *indices, tex)
    pending = 0
    for i in range(nq):
        if (not pending if compact else i % 2 == 0):
            pending = r.number(4)
        tex = pending & 65535
        pending >>= 16
        face = r.number(4)
        indices = [(face >> (8 * j)) & 255 for j in range(4)]
        if max(indices) >= n:
            raise ValueError('Invalid packed mesh quad')
        quad += pack('5H', indices[0], indices[1], indices[3], indices[2], tex)
    return (header + counted(b''.join(pack('hhh', *v[:3]) for v in verts), 6, True) +
            normals + counted(quad, 10, True) + counted(tri, 8, True) + bytes(4))


def room_geometry(data, top):
    """Packed room batches, original vertex/face unpacker 8831c..88a98."""
    r = PSReader(data)
    batches = r.number(4)
    if batches > 16:
        raise ValueError('Invalid room batch count')
    offsets = [r.number(4) for _ in range(16)]
    vertices, triangles, quads = bytearray(), bytearray(), bytearray()
    for off in offsets[:batches]:
        r.at = off
        r.take(6)
        nv, nt = r.read('BB')
        base = len(vertices) // 12
        for _ in range(nv):
            v = r.number(4)
            colour = (v >> 15) & 32767
            colour = ((colour & 31) << 10) | (colour & 992) | (colour >> 10)
            flags = (0x4000 if v & 0x40000000 else 0) | (0x2000 if v & 0x80000000 else 0)
            vertices += pack('hhHHHH', ((v >> 10) & 31) * 1024,
                             (top + ((v >> 5) & 31) * 256 + 32768) % 65536 - 32768,
                             (v & 31) * 1024, 0, flags, colour)
        for _ in range(nt):
            face = r.number(4)
            indices = [(face >> (7 * j)) & 127 for j in range(3)]
            if max(indices) >= nv:
                raise ValueError('Invalid room triangle')
            triangles += pack('4H', *(base + i for i in indices), (face >> 21) & 1023)
        done = False
        while not done:
            textures = r.number(4)
            for j in range(3):
                tex = (textures >> (j * 10)) & 1023
                if tex == 1023:
                    done = True
                    break
                face = r.number(4)
                indices = [(face >> (7 * k)) & 127 for k in range(4)]
                if max(indices) >= nv:
                    raise ValueError('Invalid room quad')
                quads += pack('5H', *(base + indices[k] for k in (0, 1, 3, 2)), tex)
    return counted(vertices, 12, True) + counted(quads, 10, True) + counted(triangles, 8, True) + bytes(2)


def decode(source, sample_index):
    q = read_level(source)
    atlas = Atlas(q['pages'], q['cluts'])
    wet = Atlas(q['pages'], q['water_cluts'])
    textures = bytearray()
    mapping = {}

    def texture(index, quad=False, room=False):
        key = index, quad, room
        if key in mapping:
            return mapping[key]
        records, width = (q['room_textures'], 48) if room else (q['textures'], 16)
        if index >= len(records) // width:
            raise ValueError('Invalid PS1 texture reference')
        x0,y0,clut,x1,y1,tile,x2,y2,flags,x3,y3,attr = struct.unpack_from('<BBHBBHBBHBBH', records, index*width)
        uv = [(x0,y0),(x1,y1),(x2,y2),(x3,y3)]
        if not quad:
            uv[3] = uv[2]
        page, mapped = atlas.put(tile, clut, uv)
        if wet.put(tile, clut, uv) != (page, mapped):
            raise ValueError('Palette bank layout differs')
        if quad:
            mapped[2], mapped[3] = mapped[3], mapped[2]
        # GPU polygon command bits are in the third UV word (8b87c).
        blend = 2 if flags & 2 else 1
        mapping[key] = len(textures)//20
        textures.extend(pack('HH', blend, page) + b''.join(pack('HH', x*256+128,y*256+128) for x,y in mapped))
        return mapping[key]

    def remap_faces(geo, room=False):
        g = bytearray(geo)
        at = 2 + struct.unpack_from('<H',g)[0]*12 if room else 12 + struct.unpack_from('<H',g,10)[0]*6
        if not room:
            normals = struct.unpack_from('<h',g,at)[0]
            at += 2 + abs(normals)*(6 if normals>0 else 2)
        for nv in (4,3):
            n = struct.unpack_from('<H',g,at)[0]
            at += 2
            for _ in range(n):
                loc = at + nv*2
                old = struct.unpack_from('<H',g,loc)[0]
                struct.pack_into('<H',g,loc,texture(old,nv==4,room))
                at += (nv+1)*2
        return g

    rooms = bytearray(pack('H',len(q['rooms'])))
    for room in q['rooms']:
        top = struct.unpack_from('<i',room['position'],12)[0]
        geo = remap_faces(room_geometry(room['mesh'],top),True)
        portals = bytearray(room['portals'])
        for off in range(0,len(portals),32):
            for v in range(4):
                at=off+10+v*6
                value=struct.unpack_from('<h',portals,at)[0]+top
                struct.pack_into('<H',portals,at,value&65535)
        ambient,mode = struct.unpack('<hh',room['ambient'])
        lights = bytearray(room['lights'])
        for off in range(0,len(lights),24):
            if not lights[off+15]:
                struct.pack_into('<i',lights,off+20,struct.unpack_from('<i',lights,off+20)[0]//4)
        rooms += (room['position'] + counted(geo,2) + counted(portals,32,True) +
                  pack('HH',room['nz'],room['nx']) + room['sectors'] + pack('hh',8191-ambient*2,mode) +
                  counted(lights,24,True) + counted(room['statics'],20,True) + room['tail'])
    offsets = [v[0] for v in struct.iter_unpack('<I',q['mesh_offsets'])]
    sky = {offsets[struct.unpack_from('<H',q['models'],i+6)[0]] for i in range(0,len(q['models']),20)
           if struct.unpack_from('<I',q['models'],i)[0]==355}
    mesh, meshmap = bytearray(), {}
    for off in sorted(set(offsets)):
        meshmap[off] = len(mesh)
        mesh += remap_faces(mesh_geometry(q['mesh'][off:], off in sky))
    sprites = bytearray()
    for l,t,r,b,clut,tile,u0,v0,u1,v1 in struct.iter_unpack('<hhhhHHBBBB',q['sprites']):
        uv = [(u0,v0),(u1,v1)]
        page,mapped = atlas.put(tile,clut,uv)
        if wet.put(tile,clut,uv)!=(page,mapped):raise ValueError('Sprite banks differ')
        (x0,y0),(x1,y1) = mapped
        sprites += pack('HBBHHhhhh',page,x0,y0,(x1-x0)*256,(y1-y0)*256,l,t,r,b)
    # The PS1 animated table indexes its room textures (gp+5750 / gp+55a4).
    a = PSReader(q['animated']); groups=[]
    for _ in range(a.number(2)):
        group=[a.number(2) for _ in range(a.number(2)+1)]
        for quad in (False,True):groups.append([texture(i,quad,True) for i in group])
    if a.at!=len(a.data):raise ValueError('Invalid animation table')
    animated=pack('H',len(groups))+b''.join(pack('H',len(g)-1)+b''.join(pack('H',v) for v in g) for g in groups)
    # Retain both authored CLUT banks in the normalized level extension.
    def tiles(bank):
        import numpy as np
        rgba=np.frombuffer(b''.join(bank.tiles),dtype=np.uint8).reshape(-1,4).astype(np.uint16)
        return (((rgba[:,0]>>3)<<10)|((rgba[:,1]>>3)<<5)|(rgba[:,2]>>3)|((rgba[:,3]>0).astype(np.uint16)<<15)).astype('<u2').tobytes()
    if len(atlas.tiles)>256:raise ValueError('PS1 atlas exceeds runtime capacity')
    so=[v[0] for v in struct.iter_unpack('<I',q['sample_offsets'])]+[len(q['samples'])]
    if (q['sample_offsets'] and len(so)-1!=q['sample_count']) or so!=sorted(so):raise ValueError('Invalid SPU offsets')
    # 75110 shifts 16.16 gameplay pitch by six: unity becomes SPU 1024,
    # one quarter of the 44100-Hz SPU clock, i.e. exactly 11025 Hz.
    samples=[sample_index(adpcm(q['samples'][a:b],rate=11025)) for a,b in zip(so,so[1:])]
    # The first 256 object textures are the PS1's flat-colour lookup strip.
    palette8, palette16 = bytearray(), bytearray()
    for i in range(256):
        x,y,clut,_,_,tile=struct.unpack_from('<BBHBBH',q['textures'],i*16)
        page,uv=atlas.put(tile,clut,[(x,y)])
        wet.put(tile,clut,[(x,y)])
        u,v=uv[0];rgba=atlas.tiles[page][(v*256+u)*4:(v*256+u)*4+4]
        palette8+=bytes(c//4 for c in rgba[:3]);palette16+=rgba
    palette=palette8+palette16
    result=pack('I',0xff180038)+palette+pack('I',len(atlas.tiles))+bytes(len(atlas.tiles)*65536)+tiles(atlas)+bytes(4)+rooms
    result+=counted(q['floors'],2)+counted(mesh,2)+counted(b''.join(pack('I',meshmap[o]) for o in offsets),4)
    for name,width in [('animations',32),('changes',6),('ranges',8),('commands',2),('trees',4),('frames',2)]:result+=counted(q[name],width)
    result+=counted(b''.join(q['models'][i:i+18] for i in range(0,len(q['models']),20)),18)+counted(q['statics'],32)+counted(sprites,16)
    for name,width in [('sequences',8),('cameras',16),('sounds',16),('boxes',8),('overlaps',2)]:result+=counted(q[name],width)
    result+=q['zones']+counted(animated,2)+counted(textures,20)+counted(q['items'],24)+bytes(8192)+counted(q['cinematic'],16,True)+counted(q['demo'],1,True)
    result+=q['sound_map']+counted(q['sound_details'],8)+counted(b''.join(pack('I',s) for s in samples),4)
    return result+b'TR3PS1V1'+pack('I',len(atlas.tiles))+tiles(wet)
