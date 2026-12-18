"""TR5 scene arrays; loader evidence 0x4a4e60, 0x4a59d0, 0x4a60e0, 0x4a6380."""
import struct
from importers.shared.binary import Reader
from .container import container, rooms


def load(path):
    report,blocks=container(path)
    room_list,floor,end=rooms(blocks[3])
    r=Reader(blocks[3]);r.pos=end
    boundaries={'objects':r.pos}
    arrays={}
    for name,stride in [('mesh_words',2),('mesh_offsets',4),('animations',40),
                        ('states',6),('dispatches',8),('commands',2),('bones',4),('frames',2)]:
        arrays[name]=r.take(r.count('I')*stride)
    moveables=[r.unpack('IHHIIHH') for _ in range(r.count('I'))]
    statics=[r.unpack('IH12hH') for _ in range(r.count('I'))]
    boundaries['sprites']=r.pos
    sprite_marker=r.take(4)
    sprites=r.take(r.count('I')*16)
    sequences=r.take(r.count('I')*8)
    boundaries['cameras']=r.pos
    cameras=r.take(r.count('I')*16)
    flybys=r.take(r.count('I')*40)
    boundaries['sounds']=r.pos
    sounds=r.take(r.count('I')*16)
    boundaries['boxes']=r.pos
    nboxes=r.count('I');boxes=r.take(nboxes*8)
    overlaps=r.take(r.count('I')*2)
    zones=r.take(nboxes*20)
    boundaries['animated_textures']=r.pos
    animated=r.take(r.count('I')*2);uv_count=r.count('B')
    boundaries['textures']=r.pos
    texture_marker=r.take(4)
    texture_raw=[r.take(40) for _ in range(r.count('I'))]
    textures=[]
    for raw in texture_raw:
        attr,page,flags=struct.unpack_from('<3H',raw)
        uv=struct.unpack_from('<8H',raw,6)
        textures.append(dict(attr=attr,page=page&0x7fff,flags=flags,
                             uv=[((uv[i]>>8)/256,(uv[i+1]>>8)/256) for i in range(0,8,2)]))
    boundaries['items']=r.pos
    items=[r.unpack('hhiiihhhH') for _ in range(r.count('I'))]
    boundaries['after_items']=r.pos
    offsets=[v[0] for v in struct.iter_unpack('<I',arrays['mesh_offsets'])]
    meshes={}
    for offset in set(offsets):
        m=Reader(arrays['mesh_words']);m.pos=offset
        center=m.unpack('3h');radius,flags=m.unpack('2H');word=m.count()
        n=word&255
        if not n:
            meshes[offset]=dict(vertices=[],quads=[],triangles=[])
            continue
        vertices=[m.unpack('3h') for _ in range(n)]
        normals,=m.unpack('h')
        normal_vectors=[m.unpack('3h') for _ in range(normals or n)] if normals>=0 else []
        if normals<0:m.take(-normals*2)
        quads=[m.unpack('6H') for _ in range(m.count())]
        triangles=[m.unpack('5H') for _ in range(m.count())]
        for f in quads+triangles:
            if any(i>=n for i in f[:-2]): raise ValueError('Bad mesh vertex')
        meshes[offset]=dict(vertices=vertices,normals=normal_vectors,quads=quads,triangles=triangles)
    for room in room_list:
        for face in room['quads']+room['triangles']:
            if (face[-2]&16383)>=len(textures): raise ValueError('Invalid texture index')
    if any(t['page']>=len(blocks[0])//262144 for t in textures):raise ValueError('Invalid page')
    if any(i[1]<0 or i[1]>=len(room_list) for i in items):raise ValueError('Invalid item room')
    return dict(report=report,blocks=blocks,rooms=room_list,floor=floor,arrays=arrays,moveables=moveables,boxes=boxes,overlaps=overlaps,zones=zones,sprites=sprites,sprite_sequences=sequences,
                statics=statics,textures=textures,texture_raw=texture_raw,items=items,boundaries=boundaries,mesh_offsets=offsets,meshes=meshes)

