"""Import the owned TR4 title assets into the unified app (no gameplay import).

Layouts originate in the local Beyond 4 research and are checked against the
supplied tomb4.exe. No external reconstruction is used. Generated caches are
private, disposable data; the executable is never distributed or run by TR4B.
"""
import argparse
from contextlib import contextmanager
import hashlib
import json
import math
from pathlib import Path
import struct
import shutil
import uuid
import zlib

from setup_import import Image
from tr4_scene import load
from tr4_lighting import room_normals, normalize, static_prelight, room_light

AUTHORITY = 'fb40d9ca66bec24497dc35917ca470e43b504556094d5fe37805f9dbae5ae947'


@contextmanager
def import_stage():
    # Python 3.12's Windows temporary-directory ACL can deny child creation
    # under the workspace sandbox. Ordinary mkdir inherits workspace access.
    root = (Path(__file__).resolve().parents[1]/'work'/'tr4-import-cache').resolve()
    root.mkdir(parents=True, exist_ok=True)
    stage = root/uuid.uuid4().hex
    stage.mkdir()
    try:
        yield stage
    except BaseException:
        print(f'Import staging retained for diagnosis: {stage}')
        raise
    else:
        resolved = stage.resolve()
        if resolved.parent != root or resolved != stage:
            raise ValueError('Unsafe import staging cleanup path')
        shutil.rmtree(resolved)


def exe_data(raw, address, length):
    pe = struct.unpack_from('<I', raw, 60)[0]
    count = struct.unpack_from('<H', raw, pe + 6)[0]
    optional = struct.unpack_from('<H', raw, pe + 20)[0]
    base = struct.unpack_from('<I', raw, pe + 52)[0]
    for i in range(count):
        at = pe + 24 + optional + i * 40
        _, rva, size, offset = struct.unpack_from('<4I', raw, at + 8)
        delta = address - base - rva
        if 0 <= delta and delta + length <= size:
            return raw[offset + delta:offset + delta + length]
    raise ValueError('Executable address outside file-backed sections')


def export_scene(scene, path):
    """BV40 room/static cache; coordinates and UVs follow the original loaders."""
    statics = {v[0]: v for v in scene['statics']}
    with path.open('wb') as f:
        def pack(fmt, *values):
            f.write(struct.pack('<' + fmt, *values))
        pack('4s4I4f', b'BV41', len(scene['blocks'][0]) // 262144,
             len(scene['rooms']), 0, 0, 0, 0, 0, 0)
        f.write(scene['blocks'][0])
        for room in scene['rooms']:
            triangles = []
            def face(vertices, indices, texture, colors, normals, flags):
                t = scene['textures'][texture & 32767]
                for tri in ((0, 1, 2), (0, 2, 3)) if len(indices) == 4 else ((0, 1, 2),):
                    row = []
                    for j in tri:
                        index=indices[j]
                        row.extend((*vertices[index], *t['uv'][j], *colors[index], *normals[index], flags[index]))
                    triangles.append((t['page'], t['attr'], row))
            geo = room['geometry']
            vertices = [((room['x'] + v[0])/1024, -v[1]/1024,
                         (room['z'] + v[2])/1024) for v in geo['vertices']]
            colors = [(((v[5] >> 10) & 31)*8/255, ((v[5] >> 5) & 31)*8/255,
                       (v[5] & 31)*8/255) for v in geo['vertices']]
            normals=[(x,-y,z) for x,y,z in room_normals(geo)]
            flags=[int(bool(v[4]&0x2000)) for v in geo['vertices']]
            for data in geo['quads'] + geo['triangles']:
                face(vertices, data[:-1], data[-1], colors, normals, flags)
            for x, y, z, rotation, shade, flags, idx in struct.iter_unpack('<iii4H', room['_raw']['statics']):
                mesh = scene['meshes'][scene['mesh_offsets'][statics[idx][1]]]
                angle = rotation * math.tau/65536
                c, s = math.cos(angle), math.sin(angle)
                vertices = [((x+c*vx+s*vz)/1024, -(y+vy)/1024,
                             (z-s*vx+c*vz)/1024) for vx, vy, vz in mesh['vertices']]
                normals=[normalize((c*nx+s*nz,-ny,-s*nx+c*nz)) for nx,ny,nz in mesh.get('normals',[])]
                if not normals:normals=[(0,0,0)]*len(vertices)
                if len(mesh.get('shades', [])) != len(vertices):
                    raise ValueError('Title static mesh requires per-vertex prelighting')
                colors=[tuple(channel/255 for channel in static_prelight(shade, value))
                        for value in mesh['shades']]
                for data in mesh['quads'] + mesh['triangles']:
                    face(vertices, data[:-2], data[-2], colors,normals,[0]*len(vertices))
            pack('6fi2I', room['x']/1024, -room['bottom']/1024, room['z']/1024,
                 room['x']/1024+room['nx'], -room['top']/1024,
                 room['z']/1024+room['nz'], room['alternate'], 0, len(triangles))
            for page, attr, row in sorted(triangles, key=lambda t: (t[1], t[0])):
                pack('2I36f', page, attr, *row)


def export_models(s,selected,path):
    models=[m for m in s['moveables'] if m[0] in selected]
    with path.open('wb') as f:
        f.write(struct.pack('<4sI',b'IT42',len(models)))
        for model in models:
            obj,count,mesh,bone,frame,animation=model
            if obj==0:
                # Lara uses the animation skeleton (slot 0), rendered skin (8).
                skin=next(m for m in s['moveables'] if m[0]==8)
                assert skin[1]==count==15
                mesh=skin[2]
            assert 0<count<=32
            f.write(struct.pack('<2I',obj,count));bone_data=bytearray(s['arrays']['bones'][bone*4:bone*4+(count-1)*16])
            if obj in (37,39):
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
                        for j in tri:
                            index=indices[j]
                            normal=normalize(m['normals'][index]) if m.get('normals') else (0,0,0)
                            row.extend((*m['vertices'][index],*t['uv'][j],1,1,1,*normal,0))
                        triangles.append((t['page'],2 if face[-1]&1 else t['attr'],row))
                f.write(struct.pack('<I',len(triangles)))
                for page,attr,row in triangles:f.write(struct.pack('<2I36f',page,attr,*row))


def lara_seams(scene, raw):
    skin=next(m for m in scene['moveables'] if m[0]==8)
    joints=next(m for m in scene['moveables'] if m[0]==9)
    def translations(model):
        result=[(0,0,0)];stack=[];position=(0,0,0)
        for flags,x,y,z in struct.iter_unpack('<4i',scene['arrays']['bones'][model[3]*4:model[3]*4+224]):
            if flags&1:position=stack.pop()
            if flags&2:stack.append(position)
            position=tuple(a+b for a,b in zip(position,(x,y,z)));result.append(position)
        return result
    skin_positions,joint_positions=translations(skin),translations(joints)
    pairs=exe_data(raw,0x4add78,56)
    result=[]
    for joint in range(1,15):
        mesh=scene['meshes'][scene['mesh_offsets'][joints[2]+joint]]
        bindings=[]
        for index,vertex in enumerate(mesh['vertices']):
            binding=(joint,1,vertex,normalize(mesh['normals'][index]))
            for bone in pairs[(joint-1)*4:(joint-1)*4+2]:
                target=scene['meshes'][scene['mesh_offsets'][skin[2]+bone]]
                for k,v in enumerate(target['vertices']):
                    if all(abs(vertex[a]+joint_positions[joint][a]-v[a]-skin_positions[bone][a])<=1 for a in range(3)):
                        binding=(bone,0,v,normalize(target['normals'][k]))
            bindings.append(binding)
        triangles=[]
        for face in mesh['quads']+mesh['triangles']:
            ids=face[:-2];texture=scene['textures'][face[-2]&32767]
            for triangle in ((0,1,2),(0,2,3)) if len(ids)==4 else ((0,1,2),):
                vertices=[]
                for k in triangle:
                    bone,center,position,normal=bindings[ids[k]]
                    vertices.append((bone,center,*position,*texture['uv'][k],*normal))
                triangles.append((texture['page'],texture['attr'],vertices))
        result.append(triangles)
    return result


def export_lara(scene,path,raw):
    with path.open('wb') as f:
        f.write(b'T4J1')
        for triangles in lara_seams(scene,raw):
            f.write(struct.pack('<I',len(triangles)))
            for page,attr,vertices in triangles:
                f.write(struct.pack('<2I',page,attr))
                for vertex in vertices:f.write(struct.pack('<2I8f',*vertex))


def export_hair(scene,path,raw,young=False):
    hair=next(m for m in scene['moveables'] if m[0]==30)
    skin=next(m for m in scene['moveables'] if m[0]==8)
    with path.open('wb') as f:
        f.write(b'T4H2' if young else b'T4H1')
        for _,x,y,z in struct.iter_unpack('<4i',scene['arrays']['bones'][hair[3]*4:hair[3]*4+112]):f.write(struct.pack('<3i',x,y,z))
        for joint in (0,7,14,8,11):
            offset=scene['mesh_offsets'][skin[2]+joint]
            f.write(struct.pack('<4i',*struct.unpack_from('<4h',scene['arrays']['mesh_words'],offset)))
        f.write(exe_data(raw,0x4b4680,32+4098))
        head=scene['meshes'][scene['mesh_offsets'][skin[2]+14]]
        for address in (0x4addbc,0x4addc8) if young else (0x4addb0,):
            for index in exe_data(raw,address,4):f.write(struct.pack('<6f',*head['vertices'][index],*normalize(head['normals'][index])))
        for address in (0x4addec,0x4addf8) if young else (0x4addec,):f.write(exe_data(raw,address,4))
        f.write(exe_data(raw,0x4ad6d4,48))
        for i in range(6):
            mesh=scene['meshes'][scene['mesh_offsets'][hair[2]+i]]
            f.write(struct.pack('<I',len(mesh['vertices'])))
            for vertex,normal in zip(mesh['vertices'],mesh['normals']):f.write(struct.pack('<6f',*vertex,*normalize(normal)))
            triangles=[]
            for face in mesh['quads']+mesh['triangles']:
                ids=face[:-2];t=scene['textures'][face[-2]&32767]
                for tri in ((0,1,2),(0,2,3)) if len(ids)==4 else ((0,1,2),):triangles.append((t['page'],t['attr'],*(ids[j] for j in tri),*(v for j in tri for v in t['uv'][j])))
            f.write(struct.pack('<I',len(triangles)))
            for triangle in triangles:f.write(struct.pack('<5I6f',*triangle))


def export_geometry(scene, path, raw):
    # Original static floor/ceiling data for title chase-camera return spans.
    player=next(item for item in scene['items'] if item[0]==0)
    anim=struct.unpack_from('<IBBH4i8h',scene['arrays']['animations'],11*40)
    low,high=struct.unpack_from('<2h',scene['arrays']['frames'],anim[0]+4)
    with path.open('wb') as f:
        f.write(struct.pack('<4s5i2hI',b'T4G1',*player[2:5],player[1],player[5],low,high,len(scene['rooms'])))
        for room in scene['rooms']:
            f.write(struct.pack('<6i',*(room[k] for k in ('x','z','bottom','top','nx','nz'))))
            f.write(room['_raw']['sectors'])
        f.write(struct.pack('<I',len(scene['floor'])//2));f.write(scene['floor'])
        f.write(exe_data(raw,0x4b56a4,16384))


def export_animation(scene, stage, raw):
    cache = stage/'CACHE'
    export_geometry(scene,cache/'geometry.bin',raw)
    # LoadSprites 475730 and the original fire emitter item records.
    with (cache/'effects.bin').open('wb') as f:
        base=next((start for obj,count,start in struct.iter_unpack('<ihh',scene['sequences']) if obj==463),-1)
        f.write(struct.pack('<4sIi',b'T4E1',len(scene['sprites'])//16,base))
        for page,unused,w,h,u0,v0,u1,v1 in struct.iter_unpack('<HHHHhhhh',scene['sprites']):
            f.write(struct.pack('<I4f',page,(u0+1)/256,(v0+1)/256,(u1-1)/256,(v1-1)/256))
        f.write(exe_data(raw,0x4b56a4,16384))
        f.write(exe_data(raw,0x4b96a4,4))
        emitters=[(index,*item[:6],item[7]) for index,item in enumerate(scene['items']) if item[0] in (143,144)]
        assert all(emitter[-1]==0 for emitter in emitters), 'Unsupported title fire variant'
        f.write(struct.pack('<I',len(emitters)))
        for emitter in emitters:f.write(struct.pack('<8i',*emitter))
    (cache/'flybys.bin').write_bytes(struct.pack('<I', len(scene['flybys'])//40)+scene['flybys'])
    packed = (stage/'DATA/CUTSEQ.PAK').read_bytes()
    archive = zlib.decompress(packed[4:])
    assert len(archive) == struct.unpack_from('<I', packed)[0]
    (cache/'cutscenes.bin').write_bytes(archive)
    selected = {0} | {m[0] for m in scene['moveables'] if m[0] >= 427}
    export_models(scene, selected, cache/'models.bin')
    export_lara(scene,cache/'lara.bin',raw)
    export_hair(scene,cache/'hair.bin',raw)
    # Original floor-trigger cutscene actions, sampled at authored camera nodes.
    events = []
    activations = []
    for c in struct.iter_unpack('<6i2B4hHi', scene['flybys']):
        x,y,z = c[:3]
        room = scene['rooms'][c[13]]
        sx,sz = (x-room['x'])//1024,(z-room['z'])//1024
        idx = struct.unpack_from('<H',room['_raw']['sectors'],8*(sx*room['nz']+sz))[0]
        event = 0
        activation = 0
        if idx:
            words = struct.unpack('<'+'H'*(len(scene['floor'])//2),scene['floor'])
            pos = idx
            while pos < len(words):
                word=words[pos];pos+=1;kind=word&31
                if kind==4:
                    pos+=1
                    while pos<len(words):
                        action=words[pos];pos+=1
                        if (action>>10)&31==13:event=action&1023
                        if (action>>10)&31==0 and (action&1023)<len(scene['items']):activation |= 1<<(action&1023)
                        if (action>>10)&31 in (1,12):pos+=1
                        if action&0x8000:break
                elif kind in (1,2,3,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21):pos+=1
                if word&0x8000:break
        events.append(event)
        activations.append(activation)
    (cache/'events.bin').write_bytes(struct.pack('<'+'I'*len(events),*events))
    (cache/'activations.bin').write_bytes(struct.pack('<'+'I'*len(events),*activations))
    animations=list(struct.iter_unpack('<IBBH4i8h',scene['arrays']['animations']))
    objects={m[0]:m for m in scene['moveables']}
    with (cache/'lighting.bin').open('wb') as lighting, (cache/'items.bin').open('wb') as f:
        lighting.write(struct.pack('<4sI',b'T4L1',len(scene['rooms'])))
        for room_data in scene['rooms']:
            light_data=room_data['_raw']['lights']
            lighting.write(struct.pack('<2I',room_data['ambient'],len(light_data)//46))
            for offset in range(0,len(light_data),46):lighting.write(room_light(light_data[offset:offset+46]))
        lighting.write(struct.pack('<I',len(scene['items'])))
        f.write(struct.pack('<I',len(scene['items'])))
        for item in scene['items']:
            obj,room,x,y,z,yaw,shade,trigger,flags=item
            m=objects[obj];a=animations[m[5]]
            count=m[1] if obj>=427 else 0
            frames=a[9]-a[8]+1 if count else 0
            lighting.write(struct.pack('<3i',room,shade,frames))
            f.write(struct.pack('<9i',obj,x,y,z,yaw,flags,count,frames,a[11]-a[8]))
            for frame in range(frames):
                offset=a[0]+(frame//max(1,a[1]))*a[2]*2
                words=struct.unpack_from('<'+'H'*a[2],scene['arrays']['frames'],offset)
                bounds=struct.unpack_from('<6h',scene['arrays']['frames'],offset)
                lighting.write(struct.pack('<3i',*((bounds[j]+bounds[j+1])>>1 for j in (0,2,4))))
                pose=list(words[6:9]);pos=9
                for joint in range(count):
                    v=words[pos];pos+=1;axis=v>>14;angles=[0,0,0]
                    if axis:angles[axis-1]=(v&0xfff)<<4
                    else:
                        packed=(v<<16)|words[pos];pos+=1
                        angles=[((packed>>20)&1023)<<6,((packed>>10)&1023)<<6,(packed&1023)<<6]
                    pose.extend(angles)
                f.write(struct.pack('<'+'H'*len(pose),*(v&65535 for v in pose)))


def import_title(iso, exe, output):
    raw = exe.read_bytes()
    if hashlib.sha256(raw).hexdigest() != AUTHORITY:
        raise ValueError('Unsupported authority executable')
    existing = output.exists()
    if existing:
        manifest = json.loads((output/'import-manifest.json').read_text())
        if manifest.get('game') != 'TR4' or manifest.get('scope') != 'title-only':
            raise ValueError('Not a title-only TR4 import')
        for entry in manifest['files']:
            p = (output/entry['path']).resolve()
            if not p.is_relative_to(output.resolve()) or hashlib.sha256(p.read_bytes()).hexdigest() != entry['sha256']:
                raise ValueError('Existing import was modified; refusing to overwrite it')
    output.parent.mkdir(parents=True, exist_ok=True)
    required = {'DATA/TITLE.TR4', 'DATA/UKLOGO.PAK', 'ENGLISH.DAT', 'SCRIPT.DAT', 'AUDIO/039_TR~1.WAV', 'DATA/CUTSEQ.PAK'}
    with import_stage() as temporary:
        stage = Path(temporary)/'PC'
        stage.mkdir()
        disc = Image(iso, 2048)
        records = []
        try:
            for entry in disc.walk(*disc.root):
                name = entry['path'].upper()
                if name not in required:
                    continue
                path = stage/name
                path.parent.mkdir(parents=True, exist_ok=True)
                data = disc.read(entry['sector'], entry['size'])
                path.write_bytes(data)
                records.append(dict(path=name, size=len(data), sha256=hashlib.sha256(data).hexdigest()))
        finally:
            disc.file.close()
        if {r['path'] for r in records} != required:
            raise ValueError('Missing required TR4 title assets')
        lang = (stage/'ENGLISH.DAT').read_bytes()
        strings = []
        for i in range(358):
            start = 0x2d8 + struct.unpack_from('<H', lang, 12+i*2)[0]
            end = lang.index(0, start)
            strings.append(bytes(v ^ 0xa5 for v in lang[start:end]))
        assert [strings[i] for i in (174, 173, 304, 336)] == [b'New Game', b'Load Game', b'Options', b'Exit']
        script = (stage/'SCRIPT.DAT').read_bytes()
        table = 0x38 + 2*script[10] + struct.unpack_from('<H', script, 12)[0]
        base = table + 2*script[9]
        title = script[base+struct.unpack_from('<H', script, table)[0]:base+struct.unpack_from('<H', script, table+2)[0]]
        assert title[-6:] == bytes([0x82, 0, 0, 0, 104, 0x83])
        logo = (stage/'DATA/UKLOGO.PAK').read_bytes()
        rgb = zlib.decompress(logo[4:])
        assert len(rgb) == struct.unpack_from('<I', logo)[0] == 512*256*3
        rgba = bytearray()
        for i in range(0, len(rgb), 3):
            rgba.extend((*rgb[i:i+3], 255 if any(rgb[i:i+3]) else 0))
        scene = load(stage/'DATA/TITLE.TR4')
        camera = struct.unpack_from('<6i2B5hi', scene['flybys'], 16*40)
        volume = struct.unpack('<i', exe_data(raw, 0x4b38ac, 4))[0]
        cache = stage/'CACHE'
        cache.mkdir()
        with (cache/'menu.bin').open('wb') as f:
            f.write(b'T4M2')
            f.write(struct.pack('<8fI', camera[0]/1024, -camera[1]/1024, camera[2]/1024,
                                camera[3]/1024, -camera[4]/1024, camera[5]/1024,
                                camera[8]/182, camera[9]*360/65536, volume))
            f.write(rgba)
            f.write(scene['blocks'][2][:262144])
            f.write(exe_data(raw, 0x4aedb0, 94*16))
            for i in (174, 173, 304, 336):
                f.write(struct.pack('<H', len(strings[i])))
                f.write(strings[i])
        export_scene(scene, cache/'title.bin')
        export_animation(scene, stage, raw)
        for path in sorted(cache.iterdir()):
            data = path.read_bytes()
            records.append(dict(path=path.relative_to(stage).as_posix(), size=len(data), sha256=hashlib.sha256(data).hexdigest()))
        (stage/'import-manifest.json').write_text(json.dumps(dict(game='TR4', format=1,
            scope='title-only', authority_sha256=AUTHORITY, files=records), indent=2)+'\n')
        if existing:
            for p in stage.rglob('*'):
                if p.is_file():
                    target = output/p.relative_to(stage)
                    target.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copyfile(p, target)
        else:
            stage.rename(output)
    print(f'Imported and verified TR4 title assets: {output}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--iso', required=True, type=Path)
    parser.add_argument('--exe', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    import_title(args.iso.resolve(), args.exe.resolve(), args.output.resolve())
