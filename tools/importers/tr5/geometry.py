"""Shared TR5 room and static mesh cache for the title and PC campaign."""
import math
import struct

def triangles(s, mesh, vertices, colors):
    out=[]
    for f in mesh['quads']+mesh['triangles']:
        ids=f[:-2];t=s['textures'][f[-2]&16383]
        for corners in ((0,1,2),(0,2,3)) if len(ids)==4 else ((0,1,2),):
            row=[]
            for j in corners:row.extend((*vertices[ids[j]],*t['uv'][j],*colors[ids[j]]))
            out.append(struct.pack('<2I24f',t['page'],t['attr'],*row))
    return out


def export_rooms(s, path, *, title=False):
    statics={v[0]:v for v in s['statics']}
    breakables=[]
    with path.open('wb') as f:
        f.write(struct.pack('<4sII',b'T5S2',len(s['blocks'][0])//262144,len(s['rooms'])))
        f.write(s['blocks'][0])
        for r in s['rooms']:
            vertices=[((r['x']+v[0])/1024,-v[1]/1024,(r['z']+v[2])/1024) for v in r['vertices']]
            colors=[(((v[6]>>16)&255)/255,((v[6]>>8)&255)/255,(v[6]&255)/255) for v in r['vertices']]
            tri=triangles(s, r,vertices,colors)
            off=208+struct.unpack_from('<I',r['_raw'],16)[0];count=struct.unpack_from('<H',r['_raw'],50)[0]
            for index,(x,y,z,yaw,shade,flags,obj) in enumerate(struct.iter_unpack('<iii4H',r['_raw'][off:off+count*20])):
                mesh=s['meshes'][s['mesh_offsets'][statics[obj][1]]]
                c,sn=math.cos(yaw*math.tau/65536),math.sin(yaw*math.tau/65536)
                vertices=[((x+c*vx+sn*vz)/1024,-(y+vy)/1024,(z-sn*vx+c*vz)/1024) for vx,vy,vz in mesh['vertices']]
                colors=[(((shade>>10)&31)*8/255,((shade>>5)&31)*8/255,(shade&31)*8/255)]*len(vertices)
                faces=triangles(s, mesh,vertices,colors)
                if not title and 50 <= obj <= 59 and flags & 1:
                    breakables.append((r['index'],index,faces))
                else:
                    tri+=faces
            alternate=struct.unpack_from('<h',r['_raw'],0x4c)[0]
            if title and alternate>=0 and r['_raw'][0x35]!=0:raise ValueError('Unverified title flip group')
            f.write(struct.pack('<iI',alternate,len(tri)));f.write(b''.join(tri))
        if breakables:
            f.write(struct.pack('<4sI',b'BRK1',len(breakables)))
            for room,index,faces in breakables:
                f.write(struct.pack('<III',room,index,len(faces)))
                f.write(b''.join(faces))


def write_mesh(f, s, mesh):
    triangles=[]
    for face in mesh['quads']+mesh['triangles']:
        indices=face[:-2];t=s['textures'][face[-2]&0x3fff]
        for tri in ((0,1,2),(0,2,3)) if len(indices)==4 else ((0,1,2),):
            row=[]
            for j in tri:
                normal=mesh['normals'][indices[j]] if mesh.get('normals') else (0,-16384,0)
                row.extend((*mesh['vertices'][indices[j]],*t['uv'][j],*(v/16384 for v in normal)))
            triangles.append((t['page'],t['attr'],row))
    f.write(struct.pack('<I',len(triangles)))
    for page,attr,row in triangles:f.write(struct.pack('<2I24f',page,attr,*row))


def export_items(s, path, inventory):
    """Store each placed moveable's mesh data once. TRC owns bones and animations."""
    placed = {item[0] for item in s['items'] if item[0] > 0}
    # The completed puzzle has a different object number from its empty socket.
    placed.update(obj+8 for obj in list(placed) if 242 <= obj <= 249)
    if 164 in placed:
        placed.add(165)  # Closed locker mesh swap, PCTomb5 43edb0.
    if 87 in placed:
        placed.update((36, 42, 48, 54, 60, 407))  # Submarine departure actors and suit.
    if 51 in placed:
        placed.add(406)  # Crew hand and holster swaps, PC 4746f5.
    if 87 in placed:
        placed.add(28)  # Right hand with crowbar, PCTomb5 433040.
    # CUTSEQ actors need not have a placed instance in the level.
    if 81 in placed:
        placed.update((144, 145))  # Spawned torpedo and suit decoy.
    if 418 in placed:
        placed.update((32,34,36,38,40,42,44))  # Deepsea Dive, clip 40.
    placed.update((8,45,47,63,419,427,429,431,432,433,439))
    placed.update(inventory)
    placed.update((1, 2, 6, 12, 13, 14, 15, 16, 367))
    models = [m for m in s['moveables'] if m[0] in placed and 0 < m[1] <= 32 and m[0] < 465]
    with path.open('wb') as f:
        f.write(struct.pack('<4sI', b'T5M1', len(models)))
        for obj, count, first, *_ in models:
            f.write(struct.pack('<II', obj, count))
            for k in range(count):
                write_mesh(f, s, s['meshes'][s['mesh_offsets'][first+k]])
