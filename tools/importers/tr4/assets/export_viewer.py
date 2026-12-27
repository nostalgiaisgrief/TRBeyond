from .config import EXE
"""Build a disposable native-viewer cache from original level assets."""
import json,math,struct
from .config import ROOT
from ..scene import load
from ..lighting import room_normals, normalize, static_prelight
from importers.shared.executable import exe_data

def uv_speed(level):
    script=(ROOT/'assets/SCRIPT.DAT').read_bytes();raw=EXE.read_bytes()
    dispatch=struct.unpack('<19I',exe_data(raw,0x451720,76))
    table=0x38+2*script[10]+struct.unpack_from('<H',script,12)[0];base=table+2*script[9]
    for index in range(script[9]):
        pos=base+struct.unpack_from('<H',script,table+2*index)[0];speed=0
        while True:
            op=script[pos];pos+=1
            if op==0x83:break
            if op==0x8b:speed=struct.unpack_from('<b',script,pos)[0] # 4518eb.
            if 0x93<=op<=0xd9:pos+=14;continue
            dest=dispatch[op-128] if 128<=op<=146 else 0
            if op in (0x81,0x82):
                file_id=script[pos+(3 if op==0x81 else 2)]
                namepos=0x38+2*script[10]+struct.unpack_from('<H',script,0x38+2*file_id)[0]
                name=script[namepos:script.index(0,namepos)].decode().replace('\\','/').split('/')[-1]
                if name.upper()==level.upper():return speed
                break
            pos+={0x4516df:1,0x4516e2:3,0x4516e7:4,0x4516f4:5,0x4516f9:9,0x4516fe:25}.get(dest,2)
    raise ValueError('Level absent from original script: '+level)

def export(level="ANGKOR1", filename="angkor.bv4", out=None, *, assets=None, speed=None):
    s=load((assets or ROOT/'assets')/f'DATA/{level}.TR4')
    out=out or ROOT/'build';out.mkdir(parents=True,exist_ok=True)
    stats={'room_triangles':0,'static_triangles':0,'static_instances':0}
    statics={v[0]:v for v in s['statics']}
    start=next((i for i in s['items'] if i[0]==0), (0,0,0,0,0,0))
    animation_bindings=[]
    with (out/filename).open('wb') as f:
        def pack(fmt,*v):f.write(struct.pack('<'+fmt,*v))
        pack('4s4I4f',b'BV42',len(s['blocks'][0])//262144,len(s['rooms']),len(s['items']),start[1],
             start[2]/1024,-start[3]/1024+0.7,start[4]/1024,start[5]*math.tau/65536)
        f.write(s['blocks'][0])
        for room in s['rooms']:
            triangles=[]
            def face(vertices,indices,texture,colors,normals,flags,kind,face_flags=0):
                t=s['textures'][texture&32767]
                for tri in ((0,1,2),(0,2,3)) if len(indices)==4 else ((0,1,2),):
                    row=[]
                    for j in tri:
                        index=indices[j]
                        row.extend((*vertices[index],*t['uv'][j],*colors[index],*normals[index],flags[index]))
                    triangles.append((t['page'],2 if face_flags&1 else t['attr'],row,texture&32767,tri));stats[kind]+=1
            geo=room['geometry']
            vertices=[((room['x']+v[0])/1024,-v[1]/1024,(room['z']+v[2])/1024) for v in geo['vertices']]
            colors=[(((v[5]>>10)&31)*8/255,((v[5]>>5)&31)*8/255,(v[5]&31)*8/255) for v in geo['vertices']]
            normals=[(x,-y,z) for x,y,z in room_normals(geo)]
            flags=[(1 if v[4]&0x2000 else 2 if v[4]&0x4000 else 0) for v in geo['vertices']]
            for face_data in geo['quads']+geo['triangles']:
                face(vertices,face_data[:-1],face_data[-1],colors,normals,flags,'room_triangles')
            for x,y,z,rotation,shade,flags,idx in struct.iter_unpack('<iii4H',room['_raw']['statics']):
                if idx not in statics:raise ValueError(f'Unknown static {idx}')
                mesh=s['meshes'][s['mesh_offsets'][statics[idx][1]]]
                angle=rotation*math.tau/65536;c=math.cos(angle);sn=math.sin(angle)
                verts=[((x+c*vx+sn*vz)/1024,-(y+vy)/1024,(z-sn*vx+c*vz)/1024) for vx,vy,vz in mesh['vertices']]
                norms=[normalize((c*nx+sn*nz,-ny,-sn*nx+c*nz)) for nx,ny,nz in mesh.get('normals',[])] or [(0,0,0)]*len(verts)
                if len(mesh.get('shades',[]))!=len(verts):raise ValueError('Static mesh requires per-vertex prelighting')
                cols=[tuple(channel/255 for channel in static_prelight(shade,value)) for value in mesh['shades']]
                for data in mesh['quads']+mesh['triangles']:
                    face(verts,data[:-2],data[-2],cols,norms,[0]*len(verts),'static_triangles',data[-1])
                stats['static_instances']+=1
            pack('6fi2I',room['x']/1024,-room['bottom']/1024,room['z']/1024,
                 room['x']/1024+room['nx'],-room['top']/1024,room['z']/1024+room['nz'],
                 room['alternate'],len(room['portal_rooms']),len(triangles))
            for raw in struct.iter_unpack('<16h',room['_raw']['portals']):
                pack('i12f',raw[0],*sum([[(room['x']+raw[4+j*3])/1024,-raw[5+j*3]/1024,
                                         (room['z']+raw[6+j*3])/1024] for j in range(4)],[]))
            ordered=sorted(triangles,key=lambda t:(t[1],t[0]))
            for page,attr,row,texture,tri in ordered:pack('2I36f',page,attr,*row)
            animation_bindings.append([(t[3],t[4]) for t in ordered])
        for item in s['items']:
            pack('2i3f',item[0],item[1],item[2]/1024,-item[3]/1024,item[4]/1024)
    stats.update(textures=len(s['textures']),unique_meshes=len(s['meshes']),items=len(s['items']),rooms=len(s['rooms']))
    # Parallel bindings preserve the stable BV42 geometry format. Only animated
    # surfaces use these original texture IDs and corner indices at runtime.
    with (out/(filename+'.animation')).open('wb') as f:
        f.write(struct.pack('<4s3Ii',b'T4A1',len(s['animated_textures'])//2,s['uv_count'],len(s['textures']),uv_speed(level) if speed is None else speed))
        f.write(s['animated_textures'])
        for t in s['textures']:f.write(struct.pack('<2I8f',t['page'],t['attr'],*(v for uv in t['uv'] for v in uv)))
        f.write(struct.pack('<I',len(animation_bindings)))
        for entries in animation_bindings:
            f.write(struct.pack('<I',len(entries)))
            for texture,tri in entries:f.write(struct.pack('<I3Bx',texture,*tri))
    if assets is None:(ROOT/f'analysis/{level.lower()}-viewer-export.json').write_text(json.dumps(stats,indent=2)+'\n')
    print(json.dumps(stats))

if __name__=='__main__':export()
