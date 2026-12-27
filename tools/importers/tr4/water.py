"""477180 water tables, including the original seeded CRT permutation."""
import struct
from importers.shared.executable import exe_data

def tables(raw, trig_address=0x4b56a4):
 trig=struct.unpack('<8192h',exe_data(raw,trig_address,16384));random=0x1d96d
 table=bytearray(21*256)
 def permutation(group,index):
  nonlocal random
  while True:
   random=(random*0x343fd+0x269ec3)&0xffffffff
   value=((random>>16)&32767)&252
   if value not in table[group*256+2:group*256+index*4:4]:return value
 for i in range(64):
  sn=trig[i*128]
  values=[(sn*63>>15,sn*16>>12,0),(sn*32>>15,0,253),(sn*64>>15,0,0),(sn*96>>15,0,4),(sn*127>>15,0,8)]
  for amplitude in (16,53,90,127):
   for shade,base in zip((31,63,95,127),(4,8,12,16)):values.append((-(sn*shade>>15),sn*amplitude>>12,base))
  for group,(shade,choppy,base) in enumerate(values):
   p=group*256+i*4;table[p:p+4]=bytes((shade&255,choppy&255,permutation(group,i),base))
 wibble=[float(trig[i*256]*8>>14) for i in range(32)]
 return bytes(table),wibble

def export(scene,path,raw,*,trig_address=0x4b56a4):
 table,wibble=tables(raw,trig_address)
 with path.open('wb') as f:
  f.write(b'T4W1'+table+struct.pack('<32fI',*wibble,len(scene['rooms'])))
  f.write(bytes(r['water'] for r in scene['rooms']))
