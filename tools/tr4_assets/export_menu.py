from .config import EXE
"""Root-EXE menu assets: language 4515f9, logo 4746ae, glyphs 463d8d.
Title camera records use the original loader's 40-byte layout; no flyby timing is inferred.
"""
import struct,zlib,hashlib,json,sys
from pathlib import Path
from .export_viewer import export
from tr4_scene import load
from .config import ROOT
EXPECTED='fb40d9ca66bec24497dc35917ca470e43b504556094d5fe37805f9dbae5ae947'
def main():
 exe=EXE.read_bytes();assert hashlib.sha256(exe).hexdigest()==EXPECTED
 # Resolve virtual addresses through the supplied PE section map.
 sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'work/python-deps'))
 import pefile
 pe=pefile.PE(data=exe)
 metrics=pe.get_data(0x4aedb0-0x400000,94*16)
 music_default=struct.unpack('<i',pe.get_data(0x4b38ac-0x400000,4))[0];assert 0<=music_default<=100
 lang=(ROOT/'assets/ENGLISH.DAT').read_bytes();strings=[]
 for i in range(358):
  pos=0x2d8+struct.unpack_from('<H',lang,12+i*2)[0];end=lang.index(0,pos);strings.append(bytes(v^0xa5 for v in lang[pos:end]))
 assert [strings[i] for i in [174,173,304,336]]==[b'New Game',b'Load Game',b'Options',b'Exit']
 logo=(ROOT/'assets/DATA/UKLOGO.PAK').read_bytes();rgb=zlib.decompress(logo[4:]);assert len(rgb)==struct.unpack_from('<I',logo)[0]==512*256*3
 rgba=bytearray()
 for i in range(0,len(rgb),3):rgba.extend((*rgb[i:i+3],255 if any(rgb[i:i+3]) else 0))
 s=load(ROOT/'assets/DATA/TITLE.TR4');b=s['blocks'][3];p=s['boundaries']['cameras'];p+=4+16*struct.unpack_from('<I',b,p)[0];count=struct.unpack_from('<I',b,p)[0];assert count;p+=4
 camera_index=16 # Original title sequence 2, camera 4; static presentation checkpoint.
 camera=struct.unpack_from('<6i2B5hi',b,p+40*camera_index)
 script=(ROOT/'assets/SCRIPT.DAT').read_bytes();table=0x38+2*script[10]+struct.unpack_from('<H',script,12)[0];base=table+2*script[9]
 title=script[base+struct.unpack_from('<H',script,table)[0]:base+struct.unpack_from('<H',script,table+2)[0]]
 # Title opcode 82: flags:u16, file:u8, music:u8 (451c40..451c56).
 assert title[-6:-1]==bytes([0x82,0,0,0,104]) and title[-1]==0x83
 title_track=title[-2]
 # Follow the root language-name scan's opcode lengths (4516c0..451703).
 dispatch=struct.unpack('<19I',pe.get_data(0x451720-0x400000,76));levels=[]
 names_start=0x38+script[10]*2
 for index in range(1,script[9]):
  pos=base+struct.unpack_from('<H',script,table+2*index)[0]
  hub_reset=0
  puzzle_labels=[struct.unpack('<H',pe.get_data(0x4ae07e+(37+j)*20-0x400000,2))[0] for j in range(40)]
  while True:
   op=script[pos];pos+=1
   if op==0x83:break
   if op==0x92:hub_reset=script[pos]  # Gameflow 451ad2.
   if 0x93<=op<=0xd9:
    slot=op-0x9f if 0x9f<=op<=0xaa else op-0xc2+12 if 0xc2<=op<=0xd1 else -1
    if 0x93<=op<=0x9e:slot=28+op-0x93  # Gameflow 451ce3, inventory table positions 65..76.
    if slot>=0:puzzle_labels[slot]=struct.unpack_from('<H',script,pos)[0]
    pos+=14;continue
   dest=dispatch[op-128] if 128<=op<=146 else 0
   if dest==0x4516ec:
    label,flags,file_id,music=struct.unpack_from('<BHBB',script,pos)
    namepos=names_start+struct.unpack_from('<H',script,0x38+2*file_id)[0]
    name=script[namepos:script.index(0,namepos)].decode().replace('\\','/')+'.TR4'
    if (ROOT/'assets'/name).is_file():levels.append(dict(script=index,label=label,file=file_id,name=strings[label].decode(),asset=name,puzzle_labels=puzzle_labels,hub_reset=hub_reset))
    else:print('Script entry without disc asset:',index,strings[label].decode(),name,flush=True)
    break
   pos+={0x4516df:1,0x4516e2:3,0x4516e7:4,0x4516f4:5,0x4516f9:9,0x4516fe:25}.get(dest,2)
 assert levels and levels[0]['asset']=='DATA/ANGKOR1.TR4'

 from .export_runtime import export_models
 export_models(s,{435,443,449,457},ROOT/'build/credit-actors.bv4')
 export('TITLE','title.bv4')
 with (ROOT/'build/menu.bv4').open('wb') as f:
  f.write(b'MN44');f.write(struct.pack('<8f',camera[0]/1024,-camera[1]/1024,camera[2]/1024,camera[3]/1024,-camera[4]/1024,camera[5]/1024,camera[8]/182,camera[9]*360/65536))
  f.write(struct.pack('<II',title_track,music_default));f.write(rgba);f.write(s['blocks'][2][:262144]);f.write(metrics)
  for text in strings:f.write(struct.pack('<H',len(text)));f.write(text)
  f.write(struct.pack('<I',len(levels)))
  for level in levels:f.write(struct.pack('<3H',level['script'],level['label'],level['file']))
  for level in levels:f.write(struct.pack('<40H',*level['puzzle_labels']))
  f.write(bytes(level['hub_reset'] for level in levels))
 (ROOT/'analysis/menu-assets.json').write_text(json.dumps(dict(reference_sha256=EXPECTED,levels=levels,menu_labels=[strings[i].decode() for i in [174,173,304,336]],camera=camera,camera_index=camera_index,title_music_track=title_track,music_volume_default=music_default,glyph_count=94,logo_sha256=hashlib.sha256(rgb).hexdigest(),scope=__doc__),indent=2)+'\n')
if __name__=='__main__':main()
