"""Import the owned startup movie/decoder; audit the absent UK boot bitmap."""
import hashlib,json,struct
from pathlib import Path
from import_tr4_title import Image,AUTHORITY,exe_data,import_stage

def main():
 root=Path(__file__).resolve().parents[1];raw=(root/'data_reference_files/TR4/PC/tomb4.exe').read_bytes()
 assert hashlib.sha256(raw).hexdigest()==AUTHORITY
 assert exe_data(raw,0x451772,9)==bytes.fromhex('33db5653e865ac0400')
 assert exe_data(raw,0x4b39c8,7)==b'uk.bmp\0'
 output=root/'Source/TR4/PC';manifest=output/'startup-manifest.json'
 if manifest.exists():
  for entry in json.loads(manifest.read_text())['files']:
   p=(output/entry['path']).resolve()
   if not p.is_relative_to(output.resolve()) or hashlib.sha256(p.read_bytes()).hexdigest()!=entry['sha256']:raise ValueError('Modified startup import: '+str(p))
 with import_stage() as stage:
  disc=Image(root/'data_reference_files/TR4/PC/tomb4.iso',2048);files={};names=[]
  try:
   for e in disc.walk(*disc.root):
    name=e['path'].upper();names.append(name)
    if name in ('FMV/FMV00.BIK','FMV/FMV01.BIK','FMV/FMV12.BIK','BINKW32.DLL'):files[name]=disc.read(e['sector'],e['size'])
  finally:disc.file.close()
  assert len(files)==4 and not any(n.endswith('/UK.BMP') or n=='UK.BMP' for n in names)
  movie=files['FMV/FMV00.BIK'];assert movie[:3]==b'BIK'
  frames=struct.unpack_from('<I',movie,8)[0];width,height,numerator,denominator=struct.unpack_from('<4I',movie,20)
  assert (frames,width,height,numerator,denominator)==(880,640,480,30,1)
  intro=files['FMV/FMV12.BIK'];assert struct.unpack_from('<I',intro,8)[0]==301 and struct.unpack_from('<4I',intro,20)==(640,480,20,1)
  records=[]
  for name,data in files.items():
   target=output/'STARTUP'/Path(name).name;target.parent.mkdir(parents=True,exist_ok=True)
   if target.exists() and not manifest.exists() and target.read_bytes()!=data:raise ValueError('Unmanaged startup asset')
   target.write_bytes(data);records.append(dict(path=target.relative_to(output).as_posix(),size=len(data),sha256=hashlib.sha256(data).hexdigest()))
  report=dict(scope='startup',authority_sha256=AUTHORITY,sequence=['FMV00.BIK','uk.bmp (absent; original load fails without dialog)','TITLE'],new_game_sequence=['TITLE New Game','FMV12.BIK','ANGKOR1'],race_ending_sequence=['CUT7 or CUT8','CUT9','FMV01.BIK','SETTOMB1'],frames=frames,rate=[numerator,denominator],files=records)
  manifest.write_text(json.dumps(report,indent=2)+'\n')
  (root/'analysis/tr4-startup-assets.json').write_text(json.dumps(report,indent=2)+'\n')
 print('Imported original startup, New Game and Race ending movies with owned Bink decoder; UK bitmap absent')
if __name__=='__main__':main()
