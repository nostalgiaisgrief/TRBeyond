"""Import Chronicles title assets from owned media; PCTomb5.exe is the authority.

TR5 room/container layouts originate in local Beyond 5 research. No runtime
dependency on that project, the original EXE, Python, or an emulator is created.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import tempfile
import shutil
import zlib
from tr5_disc import Disc, EXPECTED
from tr5_scene import load
from import_tr4_title import exe_data


def export_scene(s, cache, authority):
    def triangles(mesh, vertices, colors):
        out=[]
        for f in mesh['quads']+mesh['triangles']:
            ids=f[:-2];t=s['textures'][f[-2]&16383]
            for corners in ((0,1,2),(0,2,3)) if len(ids)==4 else ((0,1,2),):
                row=[]
                for j in corners:row.extend((*vertices[ids[j]],*t['uv'][j],*colors[ids[j]]))
                out.append(struct.pack('<2I24f',t['page'],t['attr'],*row))
        return out
    statics={v[0]:v for v in s['statics']}
    with (cache/'scene.bin').open('wb') as f:
        f.write(struct.pack('<4sII',b'T5S2',len(s['blocks'][0])//262144,len(s['rooms'])))
        f.write(s['blocks'][0])
        for r in s['rooms']:
            vertices=[((r['x']+v[0])/1024,-v[1]/1024,(r['z']+v[2])/1024) for v in r['vertices']]
            colors=[(((v[6]>>16)&255)/255,((v[6]>>8)&255)/255,(v[6]&255)/255) for v in r['vertices']]
            tri=triangles(r,vertices,colors)
            off=208+struct.unpack_from('<I',r['_raw'],16)[0];count=struct.unpack_from('<H',r['_raw'],50)[0]
            for x,y,z,yaw,shade,flags,obj in struct.iter_unpack('<iii4H',r['_raw'][off:off+count*20]):
                mesh=s['meshes'][s['mesh_offsets'][statics[obj][1]]]
                c,sn=math.cos(yaw*math.tau/65536),math.sin(yaw*math.tau/65536)
                vertices=[((x+c*vx+sn*vz)/1024,-(y+vy)/1024,(z-sn*vx+c*vz)/1024) for vx,vy,vz in mesh['vertices']]
                colors=[(((shade>>10)&31)*8/255,((shade>>5)&31)*8/255,(shade&31)*8/255)]*len(vertices)
                tri+=triangles(mesh,vertices,colors)
            alternate=struct.unpack_from('<h',r['_raw'],0x4c)[0]
            if alternate>=0 and r['_raw'][0x35]!=0:raise ValueError('Unverified title flip group')
            f.write(struct.pack('<iI',alternate,len(tri)));f.write(b''.join(tri))
    with (cache/'models.bin').open('wb') as f:
        models=[m for m in s['moveables'] if m[1]>0]
        f.write(struct.pack('<4sI',b'T5M1',len(models)))
        for obj,n,mesh,bone,frame,anim,pad in models:
            if n>32:raise ValueError('Unsupported model joint count')
            f.write(struct.pack('<II',obj,n));f.write(s['arrays']['bones'][bone*4:bone*4+(n-1)*16])
            for j in range(n):
                m=s['meshes'][s['mesh_offsets'][mesh+j]]
                tri=triangles(m,m['vertices'],[(1,1,1)]*len(m['vertices']))
                f.write(struct.pack('<I',len(tri)));f.write(b''.join(tri))
    b=s['blocks'][3];at=s['boundaries']['cameras'];at+=4+16*struct.unpack_from('<I',b,at)[0]
    count=struct.unpack_from('<I',b,at)[0];flybys=b[at+4:at+4+40*count]
    (cache/'flybys.bin').write_bytes(struct.pack('<I',count)+flybys)
    words=struct.unpack('<'+'H'*(len(s['floor'])//2),s['floor']);events=[];activations=[]
    for c in struct.iter_unpack('<6i2B4hHi',flybys):
        x,y,z=c[:3];r=s['rooms'][c[13]];sx,sz=(x-r['x'])//1024,(z-r['z'])//1024
        pos=struct.unpack_from('<H',r['_sectors'],8*(sx*r['nz']+sz))[0];event=activation=0
        if pos:
            while pos<len(words):
                word=words[pos];pos+=1;kind=word&31
                if kind==4:
                    pos+=1
                    while pos<len(words):
                        action=words[pos];pos+=1;kind2=(action>>10)&31
                        if kind2==13:event=action&1023
                        if kind2==0:activation|=1<<(action&1023)
                        if kind2 in (1,12):pos+=1
                        if action&0x8000:break
                elif kind in (1,2,3,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21):pos+=1
                if word&0x8000:break
        if event and event not in (28,29,30,31):raise ValueError('Unexpected title event')
        events.append(event);activations.append(activation)
    (cache/'events.bin').write_bytes(struct.pack('<'+'I'*count,*events))
    (cache/'activations.bin').write_bytes(struct.pack('<'+'Q'*count,*activations))
    objects={m[0]:m for m in s['moveables']};animations=list(struct.iter_unpack('<IBBH4i8h',s['arrays']['animations']))
    trig=struct.unpack('<8192h',exe_data(authority,0x50b46c,16384))
    def i32(v):return (v+2147483648)%4294967296-2147483648
    with (cache/'items.bin').open('wb') as f, (cache/'motion.bin').open('wb') as motion:
        f.write(struct.pack('<I',len(s['items'])))
        for obj,room,x,y,z,yaw,shade,trigger,flags in s['items']:
            m=objects.get(obj);n=m[1] if m else 0
            a=animations[m[5]] if n else None
            timeline=[];seen={};anim=m[5] if n else 0;frame=a[8] if n else 0
            while n and (anim,frame) not in seen:
                if len(timeline)>10000:raise ValueError('Unbounded title animation')
                seen[anim,frame]=len(timeline);timeline.append((anim,frame));a=animations[anim];frame+=1
                if frame>a[9]:anim,frame=a[10],a[11]
            loop=seen.get((anim,frame),0)
            f.write(struct.pack('<11i',obj,room,x,y,z,yaw,flags,n,len(timeline),loop,trigger))
            for anim,frame in timeline:
                a=animations[anim];offset=a[0]+((frame-a[8])//max(1,a[1]))*a[2]*2
                # AnimateItem 415655..415736: signed fixed-point forward/side velocity.
                speed=i32(a[4]+a[5]*(frame-a[8]))>>16
                speed=(speed+32768)%65536-32768
                side=i32(a[6]+a[7]*(frame-a[8]))>>16
                p=(yaw>>3)&0x1ffe;q=((yaw+16384)>>3)&0x1ffe
                dx=(i32(trig[p]*4*speed)>>14)+(i32(trig[q]*4*side)>>14)
                dz=(i32(trig[p+1]*4*speed)>>14)+(i32(trig[q+1]*4*side)>>14)
                motion.write(struct.pack('<3i',dx,0,dz))
                words2=struct.unpack_from('<'+'H'*a[2],s['arrays']['frames'],offset)
                pose=list(words2[6:9]);p=9
                for j in range(n):
                    v=words2[p];p+=1;axis=v>>14;angles=[0,0,0]
                    if axis:angles[axis-1]=(v&4095)<<4
                    else:
                        v=(v<<16)|words2[p];p+=1;angles=[((v>>20)&1023)<<6,((v>>10)&1023)<<6,(v&1023)<<6]
                    pose+=angles
                f.write(struct.pack('<'+'H'*len(pose),*(v&65535 for v in pose)))


def import_title(iso,exe,output):
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=EXPECTED:raise ValueError('Unsupported authority executable')
    if output.exists():
        manifest=json.loads((output/'import-manifest.json').read_text())
        if manifest.get('game')!='TR5' or manifest.get('scope')!='title-only':raise ValueError('Not a title-only TR5 import')
        for e in manifest['files']:
            p=(output/e['path']).resolve()
            if not p.is_relative_to(output.resolve()) or hashlib.sha256(p.read_bytes()).hexdigest()!=e['sha256']:raise ValueError('Existing import modified')
    required={'DATA/TITLE.TRC','DATA/LOGO512.PAK','DATA/CUTSEQ.BIN','ENGLISH.DAT','SCRIPT.DAT'}
    tracks=(83,86,87,91,82,76,73,69)
    music=[]
    for track in tracks:
        ptr=struct.unpack('<I',exe_data(raw,0x5108c0+track*4,4))[0]
        name=exe_data(raw,ptr,100).split(b'\0')[0].decode('ascii').upper();required.add('AUDIO/'+name);music.append(name)
    output.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.tr5-title-',dir=output.parent) as temporary:
        stage=Path(temporary);disc=Disc(iso)
        try:
            found=set()
            for e in disc.walk(*disc.root):
                name=e['path'].upper()
                if name not in required:continue
                p=stage/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(disc.read(e['sector'],e['size']));found.add(name)
        finally:disc.file.close()
        if found!=required:raise ValueError(f'Missing title assets: {required-found}')
        s=load(stage/'DATA/TITLE.TRC');cache=stage/'CACHE';cache.mkdir()
        lang=(stage/'ENGLISH.DAT').read_bytes();count=sum(struct.unpack_from('<3H',lang));base=12+2*count
        def label(i):
            at=base+struct.unpack_from('<H',lang,12+i*2)[0]
            return bytes(v^165 for v in lang[at:lang.index(0,at)])
        labels=[label(i) for i in (161,160,255,287)]
        assert labels==[b'New Game',b'Load Game',b'Options',b'Exit']
        packed=(stage/'DATA/LOGO512.PAK').read_bytes();rgb=zlib.decompress(packed[4:]);assert len(rgb)==512*256*3
        rgba=b''.join(bytes((r,g,b,0 if (r,g,b)==(255,0,255) else 255)) for b,g,r in struct.iter_unpack('3B',rgb))
        with (cache/'menu.bin').open('wb') as f:
            f.write(b'T5U1');f.write(rgba);f.write(s['blocks'][2][262144:524288]);f.write(exe_data(raw,0x507ab8,94*16))
            for label_text in labels:f.write(label_text.ljust(32,b'\0'))
            for name in music:f.write(name.encode('ascii').ljust(64,b'\0'))
        export_scene(s,cache,raw)
        records=[dict(path=p.relative_to(stage).as_posix(),size=p.stat().st_size,sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in sorted(stage.rglob('*')) if p.is_file()]
        (stage/'import-manifest.json').write_text(json.dumps(dict(game='TR5',scope='title-only',format=1,authority_sha256=EXPECTED,files=records),indent=2)+'\n')
        shutil.copytree(stage,output,dirs_exist_ok=True)
    print(f'Imported {len(records)} verified Chronicles title files into {output}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('iso','exe','output'):p.add_argument('--'+name,required=True,type=Path)
    a=p.parse_args();import_title(a.iso.resolve(),a.exe.resolve(),a.output.resolve())
