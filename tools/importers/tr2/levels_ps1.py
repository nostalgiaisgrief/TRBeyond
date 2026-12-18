"""Normalize TR2 PS1-authored levels for the shared TR2 runtime.

No PC level data is used. Geometry is expanded, never replaced. The result uses
the existing version-45 in-memory layout; original PSX files remain in Original.
"""
import struct
from importers.shared.manifest import check_cancel
from pathlib import Path
from importers.shared.audio import SampleBank
from importers.shared.ps1.adpcm import adpcm
from importers.shared.ps1.binary import PSReader, counted, pack
from importers.shared.ps1.textures import Atlas
from .math_tables import tables as math_tables

def prepare_levels(original, destination, progress=None, cancel=None):
    """Prepare a new DATA directory. Caller stages/publishes the entire source."""
    original,destination=Path(original),Path(destination)
    destination.mkdir(parents=True,exist_ok=True)
    bank = SampleBank()
    files=sorted((original/'DATA').glob('*.PSX'))
    if len(files)!=25:raise ValueError('Incomplete PS1 level set')
    for i,source in enumerate(files):
        check_cancel(cancel)
        if progress:
            progress('Preparing '+source.stem,i,len(files))
            check_cancel(cancel)
        (destination/(source.stem+'.TR2')).write_bytes(decode(source, bank.add))
    (destination/'MAIN.SFX').write_bytes(bank.data)
    (destination/'TOMBPSX.DAT').write_bytes((original/'DATA/TOMBPSX.DAT').read_bytes())
    for name,data in math_tables().items():(destination.parent/name).write_bytes(data)

def mesh_geometry(data):
    r=PSReader(data);out=bytearray(r.take(10));signed=r.read('h')[0];n=abs(signed)
    out+=pack('H',n)
    for _ in range(n):out+=r.take(6);r.take(2)
    out+=pack('h',signed)
    for _ in range(n):
        out+=r.take(6 if signed>0 else 2)
        if signed>0:r.take(2)
    coloured=[bytearray(),bytearray()]
    if signed>0:
        for j,nv in enumerate((4,3)):
            for _ in range(r.number(2)):
                indices=r.read('H'*nv);colour=r.number(4)
                if colour&0xffffff:raise ValueError('Unsupported nonblack untextured PS1 face')
                coloured[j]+=pack('H'*(nv+1),*(i//8 for i in indices),0)
    for j,nv in enumerate((4,3)):
        faces=bytearray()
        for _ in range(r.number(2)):
            indices=r.read('H'*nv);texture=r.number(2)
            if any(i%8 or i//8>=n for i in indices):raise ValueError('Invalid PS1 mesh index')
            faces+=pack('H'*(nv+1),*(i//8 for i in indices),texture)
        out+=counted(faces,(nv+1)*2,True)
    out+=counted(coloured[0],10,True)+counted(coloured[1],8,True)
    return out


def room_geometry(data, top):
    r=PSReader(data)
    n=r.number(2)
    if r.number(2)!=n:raise ValueError('Unsupported PS1 room vertex layout')
    out=bytearray(pack('H',n))
    for _ in range(n):
        v=r.number(4)
        x=((v>>10)&31)*1024
        y=top+((v>>5)&31)*256
        z=(v&31)*1024
        shade=(255-((v>>16)&255))*32+((v>>24)&31)
        out+=pack('hhhHHH',x,y,z,shade,16,shade)
    count=r.number(2)
    textures=[r.number(2) for _ in range(count)]
    r.take((-r.at)&3)
    out+=pack('H',count)
    for texture in textures:
        a,b,c,d=r.read('HHHH')
        if (a|b|c|d)&3:raise ValueError('Unaligned room vertex index')
        out+=pack('5H',a//4,b//4,d//4,c//4,texture)
    count=r.number(2);r.take((-r.at)&3);out+=pack('H',count)
    for _ in range(count):
        texture,a,b,c=r.read('HHHH')
        if (a|b|c)&3:raise ValueError('Unaligned triangle index')
        out+=pack('4H',a//4,b//4,c//4,texture)
    if r.at!=len(data):raise ValueError('Unparsed room geometry')
    return bytes(out)+pack('H',0)


def decode(source, sample_index):
    data=Path(source).read_bytes();r=PSReader(data)
    count=r.number(4)
    if count>512:raise ValueError('Invalid PS1 sample count')
    offsets=[r.number(4) for _ in range(count+1)]
    if offsets[0] or offsets!=sorted(offsets):raise ValueError('Invalid SPU offsets')
    bank=r.take(offsets[-1]);samples=[]
    # PS1 SPU pitch 744 at 44100 Hz is 8010.3515625 Hz. WAV requires an
    # integer rate; playback uses the exact original SPU step in TR2B.
    # Keep the shared TR1 decoder's default 11025 rate unchanged.
    for a,b in zip(offsets,offsets[1:]):samples.append(sample_index(adpcm(bank[a:b],rate=8010)))
    r.take(4)
    rooms=bytearray();room_count=r.number(2);rooms+=pack('H',room_count);room_quad_indices=[]
    for _ in range(room_count):
        pos=r.take(16);top=struct.unpack_from('<i',pos,12)[0]
        geo=room_geometry(r.block(2),top)
        at=2+struct.unpack_from('<H',geo)[0]*12
        for face in range(struct.unpack_from('<H',geo,at)[0]):room_quad_indices.append(len(rooms)+20+at+2+face*10+8)
        rooms+=pos+counted(geo,2)
        portals=bytearray(r.block(32,True))
        for i in range(0,len(portals),32):
            for j in range(4):
                at=i+10+j*6
                struct.pack_into('<h',portals,at,struct.unpack_from('<h',portals,at)[0]+top)
        rooms+=counted(portals,32,True)
        nz,nx=r.read('HH');rooms+=pack('HH',nz,nx)+r.take(nz*nx,8)+r.take(6)
        rooms+=counted(r.block(24,True),24,True)+counted(r.block(20,True),20,True)+r.take(4)
    floors=counted(r.block(2),2)
    mesh=r.block(2);offsets=[o[0] for o in struct.iter_unpack('<I',r.block(4))]
    expanded=bytearray();mapping={}
    for offset in sorted(set(offsets)):
        if offset>=len(mesh):raise ValueError('Invalid mesh offset')
        mapping[offset]=len(expanded);expanded+=mesh_geometry(mesh[offset:])
    anim=b''.join(counted(r.block(w),w) for w in (32,6,8,2,4,2))
    models=r.block(20)
    models=counted(b''.join(models[i:i+18] for i in range(0,len(models),20)),18)
    statics=counted(r.block(32),32)
    pages=r.block(32768);cluts=r.block(32);water_tint=r.take(4)
    atlas=Atlas(pages,cluts);textures=bytearray();palette=bytearray();palette16=bytearray()
    for i,v in enumerate(struct.iter_unpack('<BBHBBHBBHBBH',r.block(16))):
        x0,y0,clut,x1,y1,tile,x2,y2,unused,x3,y3,attr=v
        if attr not in (0,1,2):raise ValueError('Unsupported texture blend')
        if i<256:x1=x2=x3=x0;y1=y2=y3=y0
        page,uv=atlas.put(tile&16383,clut,[(x0,y0),(x1,y1),(x2,y2),(x3,y3)])
        if i<256:
            x,y=uv[0];colour=atlas.tiles[page][(y*256+x)*4:(y*256+x)*4+4]
            palette+=bytes(c//4 for c in colour[:3]);palette16+=colour
        textures+=pack('HH',attr,page)+b''.join(pack('HH',x*256+128,y*256+128) for x,y in uv)
    # PS1 texture records are in strip order for quads. Triangles use UV0..2.
    # Separate normalized descriptors preserve both interpretations and animation.
    texture_count=len(textures)//20
    for at in room_quad_indices:struct.pack_into('<H',rooms,at,struct.unpack_from('<H',rooms,at)[0]+texture_count)
    for off in mapping.values():
        n=struct.unpack_from('<H',expanded,off+10)[0];at=off+12+n*6
        normals=struct.unpack_from('<h',expanded,at)[0];at+=2+abs(normals)*(6 if normals>0 else 2)
        for face in range(struct.unpack_from('<H',expanded,at)[0]):
            index=at+2+face*10+8;struct.pack_into('<H',expanded,index,struct.unpack_from('<H',expanded,index)[0]+texture_count)
    quad_textures=bytearray(textures)
    for at in range(0,len(quad_textures),20):quad_textures[at+12:at+20]=textures[at+16:at+20]+textures[at+12:at+16]
    textures+=quad_textures
    meshes=counted(expanded,2)+counted(b''.join(pack('I',mapping[o]) for o in offsets),4)
    sprites=bytearray()
    for l,t,rr,b,clut,tile,u0,v0,u1,v1 in struct.iter_unpack('<hhhhHHBBBB',r.block(16)):
        page,uv=atlas.put(tile&16383,clut,[(u0,v0),(u1,v1)]);(x0,y0),(x1,y1)=uv
        sprites+=pack('HBBHHhhhh',page,x0,y0,(x1-x0)*256,(y1-y0)*256,l,t,rr,b)
    world=b''.join(counted(r.block(w),w) for w in (8,16,16))
    boxes=r.block(8)
    world+=counted(boxes,8)+counted(r.block(2),2)+r.take(len(boxes)//8,20)
    animated=r.block(2);a=PSReader(animated);ranges=a.number(2);groups=[]
    for _ in range(ranges):
        n=a.number(2)+1;groups.append([a.number(2) for _ in range(n)])
    if a.at!=len(animated):raise ValueError('Invalid texture animation groups')
    animated=pack('H',ranges*2)
    for offset in (0,texture_count):
        for group in groups:animated+=pack('H',len(group)-1)+b''.join(pack('H',v+offset) for v in group)
    world+=counted(animated,2)+counted(r.block(24),24)
    r.take(4);sound_map=r.take(740);details=r.block(8)
    if r.number(4)!=count:raise ValueError('Sound sample count mismatch')
    cinematic=counted(r.block(16,True),16,True)
    demo=r.block(1)
    if r.at!=len(data):raise ValueError('Unparsed PS1 level data')
    if len(demo)>65535:raise ValueError('Demo too large')
    tiles=bytearray()
    for tile in atlas.tiles:
        for at in range(0,len(tile),4):
            red,green,blue,alpha=tile[at:at+4]
            tiles+=pack('H',((red*31//255)<<10)|((green*31//255)<<5)|(blue*31//255)|(32768 if alpha else 0))
    if len(palette)!=768 or len(palette16)!=1024:raise ValueError('Missing PS1 flat colour table')
    header=pack('I',45)+palette+palette16+pack('I',len(atlas.tiles))+bytes(len(atlas.tiles)*65536)+tiles+bytes(4)
    return (header+rooms+floors+meshes+anim+models+statics+counted(textures,20)+counted(sprites,16)+world+
            bytes(8192)+cinematic+counted(demo,1,True)+sound_map+counted(details,8)+counted(b''.join(pack('I',s) for s in samples),4)+
            b'TR2WATR1'+water_tint[:3]+b'\0')
