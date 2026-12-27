from .config import EXE
from importers.shared.executable import exe_data
"""Disposable gameplay cache: original level records and root EXE trig constants."""
import hashlib,struct
from .config import ROOT
from ..edition import RETAIL
from ..scene import load
from .sound_assets import export as sound_export

def export_models(s,selected,path):
    models=[m for m in s['moveables'] if m[0] in selected]
    with path.open('wb') as f:
        f.write(struct.pack('<4sI',b'IT41',len(models)))
        for model in models:
            obj,count,mesh,bone,frame,animation=model
            assert 0<count<=32
            f.write(struct.pack('<2I',obj,count));bone_data=bytearray(s['arrays']['bones'][bone*4:bone*4+(count-1)*16])
            if obj==39:
                for offset in [0x60,0x140]:struct.pack_into('<I',bone_data,offset,struct.unpack_from('<I',bone_data,offset)[0]|12)
            if obj==73:
                for offset in [0xc0,0xd0]:struct.pack_into('<I',bone_data,offset,struct.unpack_from('<I',bone_data,offset)[0]|24)
            if obj in (41,43):
                for offset in (7*16,22*16):struct.pack_into('<I',bone_data,offset,struct.unpack_from('<I',bone_data,offset)[0]|12)
            if obj==47:
                for offset,flags in ((0x70,12),(0x120,8)):struct.pack_into('<I',bone_data,offset,struct.unpack_from('<I',bone_data,offset)[0]|flags)
            if obj==91:
                for offset,flags in ((0,8),(2*16,12)):struct.pack_into('<I',bone_data,offset,struct.unpack_from('<I',bone_data,offset)[0]|flags)
            f.write(bone_data)
            for i in range(count):
                m=s['meshes'][s['mesh_offsets'][mesh+i]];triangles=[]
                for face in m['quads']+m['triangles']:
                    indices=face[:-2];t=s['textures'][face[-2]&0x7fff]
                    for tri in ((0,1,2),(0,2,3)) if len(indices)==4 else ((0,1,2),):
                        row=[]
                        for j in tri:row.extend((*m['vertices'][indices[j]],*t['uv'][j],1,1,1))
                        triangles.append((t['page'],t['attr'],row))
                f.write(struct.pack('<I',len(triangles)))
                for page,attr,row in triangles:f.write(struct.pack('<2I24f',page,attr,*row))

def export(level="ANGKOR1", out=None, *, assets=None, raw=None, edition=RETAIL, include_sound=True):
    assets=assets or ROOT/"assets"
    s=load(assets/f'DATA/{level}.TR4')
    out=out or ROOT/'build';out.mkdir(parents=True,exist_ok=True)
    if raw is None:raw=EXE.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=edition.sha256:raise ValueError("Wrong TR4 executable edition")
    if include_sound:
        sound_export(assets/f'DATA/{level}.TR4',s,out/'sounds.bv4')
    with (out/'runtime.bv4').open('wb') as f:
        def pack(fmt,*v):f.write(struct.pack('<'+fmt,*v))
        pack('4s',b'RT58')
        for key in ['animations','states','dispatches','commands','frames']:
            b=s['arrays'][key];pack('I',len(b));f.write(b)
        f.write(exe_data(raw, edition.trig,16384))
        f.write(exe_data(raw, edition.atan,4130))
        lara=next(m for m in s['moveables'] if m[0]==0)
        f.write(s['arrays']['bones'][lara[3]*4:lara[3]*4+224])
        for j in range(15):
            # InitialiseLaraMeshes 430140 replaces slot 0 mesh pointers with skin 8.
            skin_collision=next(m for m in s['moveables'] if m[0]==8)
            offset=s['mesh_offsets'][skin_collision[2]+j];f.write(s['arrays']['mesh_words'][offset:offset+8])
        dart=next((m for m in s['moveables'] if m[0]==114),None)
        if dart:
            offset=s['mesh_offsets'][dart[2]];f.write(s['arrays']['mesh_words'][offset:offset+8]);pack('i',dart[5])
        else:pack('4hi',0,0,0,0,-1)
        start=next(i for i in s['items'] if i[0]==0)
        pack('5i',start[2],start[3],start[4],start[5],start[1])
        pack('I',len(s['rooms']))
        for r in s['rooms']:
            pack('6i',r['x'],r['z'],r['bottom'],r['top'],r['nx'],r['nz'])
            f.write(r['_raw']['sectors'])
            pack('2i',r['alternate'],r['group'])
            pack('i',r['flags'])
            pack('I',len(r['portal_rooms'])*4)
            for neighbor in r['portal_rooms']:pack('i',neighbor)
        pack('I',len(s['floor']));f.write(s['floor'])
        definitions={m[0]:m for m in s['statics']};instances=[]
        for ri,r in enumerate(s['rooms']):
            for x,y,z,angle,shade,flags,idx in struct.iter_unpack('<iii4H',r['_raw']['statics']):
                definition=definitions[idx]
                # Second bounds set is collision, first is visibility.
                if definition[-1]&1:continue
                instances.append((ri,x,y,z,angle,*definition[8:14]))
        pack('I',len(instances))
        for row in instances:pack('11i',*row)
        objects={m[0]:m for m in s['moveables']}
        pack('I',len(s['items']))
        for item in s['items']:pack('10i',*item,objects[item[0]][5])
        pack('I',len(s['cameras']));f.write(s['cameras'])
        pack('I',len(s['ai_markers']));f.write(s['ai_markers'])
        f.write(exe_data(raw, 0x4ad458,122))
        for key in ['boxes','overlaps','zones']:pack('I',len(s[key]));f.write(s[key])
        # Level opcode 81: name byte, flags word, file byte, music byte.
        script=(assets/'SCRIPT.DAT').read_bytes();names=0x38+script[10]*2;table=names+struct.unpack_from('<H',script,12)[0];base=table+2*script[9];ambient=None
        for index in range(1,script[9]):
            begin=base+struct.unpack_from('<H',script,table+2*index)[0];end=base+(struct.unpack_from('<H',script,table+2*(index+1))[0] if index+1<script[9] else struct.unpack_from('<H',script,14)[0])
            command=script[begin:end][-7:];assert command[0]==0x81 and command[-1]==0x83
            namepos=names+struct.unpack_from('<H',script,0x38+command[4]*2)[0];name=script[namepos:script.index(0,namepos)].decode().split('\\')[-1]
            if name==level:ambient=command[5];break
        assert ambient is not None and ambient<112,(level,ambient)
        pack('i',ambient)
        f.write(exe_data(raw, 0x4ad4d4,61));f.write(exe_data(raw, 0x4ad518,420))
        crumble=next((m for m in s['moveables'] if m[0]==118),None) if level=='ANG_RACE' else None
        if crumble:
            assert crumble[1]==5
            pack('i',crumble[2]*2)
            f.write(s['arrays']['bones'][crumble[3]*4:crumble[3]*4+64])
            for j in range(1,5):
                mesh=s['meshes'][s['mesh_offsets'][crumble[2]+j]]
                pack('I',len(mesh['vertices']))
                for vertex in mesh['vertices']:pack('3h',*vertex)
                # ShatterObject visits triangles first, then one triangle
                # (vertices 0,1,3) for each quad, at most 32 fragments.
                faces=[(face,(0,1,2)) for face in mesh['triangles']]+[(face,(0,1,3)) for face in mesh['quads']]
                pack('I',len(faces))
                for face,corners in faces:
                    texture=s['textures'][face[-2]&0x7fff]
                    pack('3H2x2I6f',*(face[k] for k in corners),texture['page'],face[-1],*(v for k in corners for v in texture['uv'][k]))
        else:
            pack('i',-1);f.write(bytes(64+4*8))
        # Original mesh spheres and skeletons for reconstructed solid callbacks.
        # The root registration loop 45e6df assigns ObjectCollision to these
        # scenery slots. The separate 45e6fb loop leaves 451..457 non-solid.
        placed={item[0] for item in s['items']}
        solid_slots=placed.intersection(range(427,450))
        holes=placed.intersection(range(260,272))
        solid_slots.update(holes)
        solid_slots.update(slot+12 for slot in holes)
        solid_slots.update(placed.intersection(range(284,290)))
        if level!='ANG_RACE':solid_slots.update(placed.intersection({317}))
        if level=='ANG_RACE':solid_slots.add(306)
        if level=='SETTOMB1':solid_slots.update((37,91,106,134,172,321))
        if level=='SETTOMB2':solid_slots.update((47,91,136,321))
        solids=[m for m in s['moveables'] if m[0] in solid_slots]
        pack('I',len(solids))
        for model in solids:
            obj,count,mesh,bone,frame,animation=model
            assert 0<count<=32
            pack('2I',obj,count)
            f.write(s['arrays']['bones'][bone*4:bone*4+(count-1)*16])
            for j in range(count):
                offset=s['mesh_offsets'][mesh+j];f.write(s['arrays']['mesh_words'][offset:offset+8])
        animations={m[0]:(-1 if m[5]==65535 else m[5]) for m in s['moveables']}
        pack('465h',*(animations.get(obj,-1) for obj in range(465)))
        pack('I',len(s['flybys']));f.write(s['flybys'])
        audio=list((assets/'AUDIO').glob('*.WAV'))
        for track in range(112):
            name=exe_data(raw, edition.audio+track*64,64).split(b'\0')[0].decode('ascii')
            matches=[p for p in audio if p.name[:4].lower()==name[:4].lower()]
            if not matches and edition.sparse_audio:
                # Keep the original filename for absent tracks. Never redirect to retail.
                f.write(name.encode('ascii').ljust(64,b'\0'))
                continue
            if len(matches)!=1:raise ValueError(f'Expected one audio file for {track}: {name}')
            f.write(matches[0].name.encode('ascii').ljust(64,b'\0'))
        f.write(exe_data(raw, edition.seed,4))
        pack('3i',index,struct.unpack_from('<H',command,2)[0],int(90 in objects))
    if index in (36,37,38):
        models=[m for m in s['moveables'] if m[0] in placed.intersection({41,43,45,90,91,102,135,148,154,155,306,345,348})]
        with (out/'horus-solids.bv4').open('wb') as f:
            pack('I',len(models))
            for obj,count,mesh,bone,frame,animation in models:
                pack('2I',obj,count);f.write(s['arrays']['bones'][bone*4:bone*4+(count-1)*16])
                for j in range(count):
                    at=s['mesh_offsets'][mesh+j];f.write(s['arrays']['mesh_words'][at:at+8])
    # Skin meshes retain local coordinates; runtime applies the animation hierarchy.
    skin=next(m for m in s['moveables'] if m[0]==8)
    with (out/'lara.bv4').open('wb') as f:
        f.write(b'LR42')
        for i in range(15):
            mesh=s['meshes'][s['mesh_offsets'][skin[2]+i]];triangles=[]
            for face in mesh['quads']+mesh['triangles']:
                indices=face[:-2];t=s['textures'][face[-2]&0x7fff]
                for tri in ((0,1,2),(0,2,3)) if len(indices)==4 else ((0,1,2),):
                    row=[]
                    for j in tri:row.extend((*mesh['vertices'][indices[j]],*t['uv'][j],1,1,1))
                    triangles.append((t['page'],t['attr'],row))
            f.write(struct.pack('<I',len(triangles)))
            for page,attr,row in triangles:f.write(struct.pack('<2I24f',page,attr,*row))
        # 0x430f70 binds seams to the two skin meshes named at 0x4add78.
        # Each world bind-coordinate component may differ by at most one unit.
        joints=next(m for m in s['moveables'] if m[0]==9)
        def translations(obj):
            result=[(0,0,0)];stack=[];pos=(0,0,0)
            for flags,x,y,z in struct.iter_unpack('<4i',s['arrays']['bones'][obj[3]*4:obj[3]*4+224]):
                if flags&1:pos=stack.pop()
                if flags&2:stack.append(pos)
                pos=tuple(a+b for a,b in zip(pos,(x,y,z)));result.append(pos)
            return result
        skin_pos,joint_pos=translations(skin),translations(joints)
        pairs=exe_data(raw, 0x4add78,56)
        for i in range(1,15):
            mesh=s['meshes'][s['mesh_offsets'][joints[2]+i]];bindings=[]
            for vertex in mesh['vertices']:
                binding=(i,1,vertex)
                for bone in pairs[(i-1)*4:(i-1)*4+2]:
                    target=s['meshes'][s['mesh_offsets'][skin[2]+bone]]
                    for v in target['vertices']:
                        if all(abs(vertex[k]+joint_pos[i][k]-v[k]-skin_pos[bone][k])<=1 for k in range(3)):
                            binding=(bone,0,v)
                bindings.append(binding)
            triangles=[]
            for face in mesh['quads']+mesh['triangles']:
                indices=face[:-2];t=s['textures'][face[-2]&0x7fff]
                for tri in ((0,1,2),(0,2,3)) if len(indices)==4 else ((0,1,2),):
                    triangles.append((t,[(*bindings[indices[j]][:2],*bindings[indices[j]][2],*t['uv'][j]) for j in tri]))
            f.write(struct.pack('<I',len(triangles)))
            for t,vertices in triangles:
                f.write(struct.pack('<2I',t['page'],t['attr']))
                for v in vertices:f.write(struct.pack('<2I5f',*v))
    # LoadSprites 475730: four signed UV endpoints, inset by one 1/256 unit.
    with (out/'sprites.bv4').open('wb') as f:
        base=next((start for obj,count,start in struct.iter_unpack('<ihh',s['sequences']) if obj==463),-1)
        f.write(struct.pack('<4sIi',b'SP41',len(s['sprites'])//16,base))
        for page,unused,w,h,u0,v0,u1,v1 in struct.iter_unpack('<HHHHhhhh',s['sprites']):
            f.write(struct.pack('<I4f',page,(u0+1)/256,(v0+1)/256,(u1-1)/256,(v1-1)/256))
    selected={39,73,132,150,151,152,306,315,318,336,368,369,417,*range(175,203),*range(322,330)}
    selected.update((349,351,352,353,354,355,356,357,358,359,361,362,363,364,366,367,373))
    selected.update(placed.intersection(range(427,458)))
    selected.update(placed.intersection(range(203,215)));selected.update(placed.intersection(range(284,296)))
    selected.update(placed.intersection({113,246,296,300,317,345,348,370,*range(252,258)}))
    if index in (36,37,38):selected.add(1);selected.update(placed.intersection({41,43,45,90,91,102,135,154,155}))
    if index==38:selected.add(384)
    if index==36:selected.update((29,42,44,247))
    for socket in placed.intersection(range(260,272)):selected.update((socket,socket+12))
    if level=='SETTOMB2':selected.update((1,36,47,91,136,321,344))
    if level=='ANG_RACE':selected.update((118,431,443,449,453,455,457))
    if level=='SETTOMB1':selected.update((1,37,91,106,134,172,321,260,261,272,273,418))
    if edition.include_placed:selected.update(placed)
    export_models(s,selected,out/'items.bv4')
    print('Exported original animation tables, skeleton, skin, items, sectors and trig constants')

if __name__=='__main__':export()
