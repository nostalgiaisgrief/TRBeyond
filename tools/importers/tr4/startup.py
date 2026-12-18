"""Import the owned startup movie/decoder; audit the absent UK boot bitmap."""
import hashlib,json,struct
from pathlib import Path
from importers.shared.staging import publish_assets, staging
from importers.shared.manifest import check_cancel
from importers.shared.disc import Image
from importers.shared.executable import exe_data
from .title import AUTHORITY

def main(cancel=None, *, root=None):
 if root is None:root=Path(__file__).resolve().parents[3]
 raw=(root/'data_reference_files/TR4/PC/tomb4.exe').read_bytes()
 assert hashlib.sha256(raw).hexdigest()==AUTHORITY
 assert exe_data(raw,0x451772,9)==bytes.fromhex('33db5653e865ac0400')
 assert exe_data(raw,0x4b39c8,7)==b'uk.bmp\0'
 output=root/'Source/TR4/PC'
 with staging(output) as stage:
  disc=Image(root/'data_reference_files/TR4/PC/tomb4.iso',2048);files={};names=[]
  try:
   for e in disc.walk(*disc.root):
    check_cancel(cancel)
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
   target=stage/'STARTUP'/Path(name).name;target.parent.mkdir(parents=True,exist_ok=True)
   target.write_bytes(data);records.append(dict(path=target.relative_to(stage).as_posix(),size=len(data),sha256=hashlib.sha256(data).hexdigest()))
  report=dict(scope='startup',authority_sha256=AUTHORITY,sequence=['FMV00.BIK','uk.bmp (absent; original load fails without dialog)','TITLE'],new_game_sequence=['TITLE New Game','FMV12.BIK','ANGKOR1'],race_ending_sequence=['CUT7 or CUT8','CUT9','FMV01.BIK','SETTOMB1'],frames=frames,rate=[numerator,denominator],files=records)
  publish_assets(stage, output, report, 'TR4', 'PC', name='startup-manifest.json', cancel=cancel)
  (root/'analysis/tr4-startup-assets.json').write_text(json.dumps(report,indent=2)+'\n')
 print('Imported original startup, New Game and Race ending movies with owned Bink decoder; UK bitmap absent')
if __name__=='__main__':main()
