from .config import EXE
"""Embedded sample layout from root LoadSamples 476260 / decoder setup 473570.

The MS ADPCM decoder is checked against the same Windows ACM codec used by
the original. The root's playback buffer uses the stored decoded size minus
32, rather than the WAV fact chunk's nominal duration.
"""
import hashlib,struct
from importers.shared.binary import Reader

def wav_chunks(wav):
 if wav[:4]!=b'RIFF' or wav[8:12]!=b'WAVE':raise ValueError('Invalid sample WAV')
 chunks={};at=12
 while at+8<=len(wav):
  kind=wav[at:at+4];size=struct.unpack_from('<I',wav,at+4)[0];at+=8
  if at+size>len(wav):raise ValueError('Truncated sample WAV')
  chunks[kind]=wav[at:at+size];at+=size+(size&1)
 return chunks

def decode(wav):
 chunks=wav_chunks(wav);fmt=chunks[b'fmt '];tag,channels,rate,average,block,bits,extra=struct.unpack_from('<HHIIHHH',fmt)
 if (tag,channels,rate,bits)!=(2,1,22050,4):raise ValueError('Unsupported original sample format')
 samples,ncoeff=struct.unpack_from('<HH',fmt,18);coeff=list(struct.iter_unpack('<hh',fmt[22:22+ncoeff*4]));data=chunks[b'data'];out=[]
 adaptation=(230,230,230,230,307,409,512,614,768,614,512,409,307,230,230,230)
 for at in range(0,len(data),block):
  b=data[at:at+block]
  if len(b)<7:raise ValueError('Truncated ADPCM block')
  predictor=b[0];delta,s1,s2=struct.unpack_from('<hhh',b,1);c1,c2=coeff[predictor];out.extend((s2,s1));count=2
  for byte in b[7:]:
   for nibble in (byte>>4,byte&15):
    if count>=samples:break
    numerator=s1*c1+s2*c2;value=(numerator>>8)+(nibble if nibble<8 else nibble-16)*delta
    value=max(-32768,min(32767,value));out.append(value);s2,s1=s1,value;delta=max(16,adaptation[nibble]*delta//256);count+=1
 return struct.pack('<'+'h'*len(out),*out)

def embedded_samples(path,offset):
 r=Reader(path.read_bytes());r.pos=offset;result=[]
 for _ in range(r.count('I')):
  decoded,packed=r.unpack('II');wav=r.take(packed);result.append((decoded-32,wav))
 if r.pos!=len(r.data):raise ValueError('Unexpected sample trailer')
 return result

def export(path,scene,target):
 """SN41 cache contains the exact PCM buffers supplied to DirectSound.

 473710 reuses a 256 KiB ACM scratch allocation. Preserve its previous tail
 when a stored playback length exceeds the bytes decoded for a sample.
 Refuse to guess if a level ever reads an uninitialized part of that buffer.
 """
 digest=hashlib.sha256(path.read_bytes()).digest();signature=b'SN41'+digest
 if target.exists():
  with target.open('rb') as f:
   if f.read(len(signature))==signature:return
 samples=embedded_samples(path,scene['report']['trailing_offset'])
 if len(samples)!=len(scene['sample_indices'])//4:raise ValueError('Sample count mismatch')
 scratch=bytearray(0x40000);initialized=0;buffers=[]
 for length,wav in samples:
  pcm=decode(wav)
  if not 0<=length<=len(scratch) or len(pcm)>len(scratch):raise ValueError('Sample scratch overflow')
  scratch[:len(pcm)]=pcm;initialized=max(initialized,len(pcm))
  if length>initialized:raise ValueError('Original sample reads uninitialized scratch bytes')
  buffers.append(bytes(scratch[:length]))
 temporary=target.with_suffix('.tmp')
 with temporary.open('wb') as f:
  f.write(signature)
  for key in ('sound_map','sound_info','sound_emitters','sample_indices'):
   data=scene[key];f.write(struct.pack('<I',len(data)));f.write(data)
  f.write(struct.pack('<I',len(buffers)))
  for pcm in buffers:f.write(struct.pack('<I',len(pcm)));f.write(pcm)
 temporary.replace(target)
