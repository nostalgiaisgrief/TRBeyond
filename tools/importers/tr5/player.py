"""Chronicles player meshes and joint bindings from the installed level."""
import struct
from .geometry import write_mesh
from importers.shared.executable import exe_data


def export_player(s, path, authority):
    def exe_bytes(address, length):
        return exe_data(authority, address, length)
    objects = {m[0]: m for m in s['moveables']}
    skin=next(m for m in s['moveables'] if m[0]==8)
    with (path).open('wb') as f:
        f.write(b'LR52')
        for i in range(15):
            write_mesh(f, s, s['meshes'][s['mesh_offsets'][skin[2]+i]])
        # 0x456ae0 binds seams to the two skin meshes named at 0x508cb4.
        # Each world bind-coordinate component may differ by at most one unit.
        if 9 not in objects:f.write(bytes(14*4))
        else:
            joints=objects[9]
            def translations(obj):
                result=[(0,0,0)];stack=[];pos=(0,0,0)
                for flags,x,y,z in struct.iter_unpack('<4i',s['arrays']['bones'][obj[3]*4:obj[3]*4+224]):
                    if flags&1:pos=stack.pop()
                    if flags&2:stack.append(pos)
                    pos=tuple(a+b for a,b in zip(pos,(x,y,z)));result.append(pos)
                return result
            skin_pos,joint_pos=translations(skin),translations(joints)
            pairs=exe_bytes(0x508cb4,56)
            bend_pairs=exe_bytes(0x5119fc,28)
            for i in range(1,15):
                mesh=s['meshes'][s['mesh_offsets'][joints[2]+i]];bindings=[]
                for vertex in mesh['vertices']:
                    center_bone=bend_pairs[(i-1)*2+1]
                    binding=(center_bone if center_bone!=255 else i,1,vertex)
                    for bone in pairs[(i-1)*4:(i-1)*4+2]:
                        target=s['meshes'][s['mesh_offsets'][skin[2]+bone]]
                        for v in target['vertices']:
                            if all(abs(vertex[k]+joint_pos[i][k]-v[k]-skin_pos[bone][k])<=1 for k in range(3)):
                                binding=(bone,0,v)
                    bindings.append(binding)
                triangles=[]
                for face in mesh['quads']+mesh['triangles']:
                    indices=face[:-2];t=s['textures'][face[-2]&0x3fff]
                    for tri in ((0,1,2),(0,2,3)) if len(indices)==4 else ((0,1,2),):
                        triangles.append((t,[(*bindings[indices[j]][:2],*bindings[indices[j]][2],*t['uv'][j],*(v/16384 for v in mesh['normals'][indices[j]])) for j in tri]))
                f.write(struct.pack('<I',len(triangles)))
                for t,vertices in triangles:
                    f.write(struct.pack('<2I',t['page'],t['attr']))
                    for v in vertices:f.write(struct.pack('<2I8f',*v))

        hair = objects.get(30)
        count = 6 if hair and hair[1] == 6 else 0
        f.write(struct.pack('<I', count))
        if count:
            for j in range(count):
                write_mesh(f, s, s['meshes'][s['mesh_offsets'][hair[2]+j]])
            for j in range(6):
                at = hair[3]*4+j*16+4
                f.write(s['arrays']['bones'][at:at+12])
            for j in [0, 7, 14, 8, 11]:
                offset = s['mesh_offsets'][skin[2]+j]
                f.write(struct.pack('<4i', *struct.unpack_from('<4h', s['arrays']['mesh_words'], offset)))
