"""Build Angkor's native gameplay caches from owned disc data in project staging."""
import argparse,hashlib,json,shutil,struct,zlib
from pathlib import Path
from import_tr4_title import AUTHORITY, Image, import_stage, export_hair, export_models, export_lara, exe_data
from tr4_scene import load
from tr4_lighting import room_light

def export_lit_models(scene,destination,raw):
 # Retain the runtime exporter's exact selected object bank.
 data=(destination/'items.bv4').read_bytes();assert data[:4]==b'IT41'
 count=struct.unpack_from('<I',data,4)[0];offset=8;selected=set()
 for _ in range(count):
  obj,meshes=struct.unpack_from('<2I',data,offset);selected.add(obj);offset+=8+(meshes-1)*16
  for _ in range(meshes):
   triangles=struct.unpack_from('<I',data,offset)[0];offset+=4+triangles*104
 assert offset==len(data)
 definitions=exe_data(raw,0x4ae070,119*20)
 selected.update(struct.unpack_from('<h',definitions,i*20)[0] for i in range(119))
 # Race ending actors from owned CUTSEQ.PAK clips 7, 8 and 9.
 if any(m[0]==64 for m in scene['moveables']):selected.update((17,18,19,20,21,22,39,42,44,54,56,58,60,62,64))
 (destination/'inventory.bv4').write_bytes(b'T4I1'+definitions)
 export_models(scene,selected,destination/'items.bv4')
 temporary=destination/'lara-model.tmp';export_models(scene,{0},temporary)
 body=temporary.read_bytes();assert struct.unpack_from('<3I',body,4)==(1,0,15)
 export_lara(scene,temporary,raw);seams=temporary.read_bytes();temporary.unlink()
 (destination/'lara.bv4').write_bytes(b'LR43'+body[240:]+seams[4:])
 with (destination/'lighting.bv4').open('wb') as f:
  f.write(struct.pack('<4sI',b'T4L2',len(scene['rooms'])))
  for room in scene['rooms']:
   data=room['_raw']['lights'];lights=[];fog=[]
   for offset in range(0,len(data),46):
    record=data[offset:offset+46]
    if record[15]==4:fog.append(record)
    else:lights.append(room_light(record))
   f.write(struct.pack('<3I',room['ambient'],len(lights),len(fog)))
   f.write(b''.join(lights));f.write(b''.join(fog))

def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--iso',type=Path,default=Path('data_reference_files/TR4/PC/tomb4.iso'))
 p.add_argument('--exe',type=Path,default=Path('data_reference_files/TR4/PC/tomb4.exe'))
 p.add_argument('--output',type=Path,default=Path('Source/TR4/PC/LEVELS/ANGKOR1'))
 args=p.parse_args();output=args.output.resolve();exe=args.exe.resolve()
 if hashlib.sha256(exe.read_bytes()).hexdigest()!=AUTHORITY:raise ValueError('Unsupported original executable')
 manifest=output/'native-manifest.json'
 if manifest.exists():
  for entry in json.loads(manifest.read_text())['files']:
   path=(output/entry['path']).resolve()
   if not path.is_relative_to(output) or hashlib.sha256(path.read_bytes()).hexdigest()!=entry['sha256']:raise ValueError('Modified native import: '+str(path))
 with import_stage() as stage:
  assets=stage/'assets';assets.mkdir();(stage/'analysis').mkdir();(stage/'build').mkdir()
  disc=Image(args.iso.resolve(),2048)
  required={'DATA/ANGKOR1.TR4','DATA/ANG_RACE.TR4','DATA/SETTOMB1.TR4','DATA/SETTOMB2.TR4','DATA/TITLE.TR4','DATA/UKLOGO.PAK','DATA/CUTSEQ.PAK','SCRIPT.DAT','ENGLISH.DAT'}
  found=set()
  try:
   for entry in disc.walk(*disc.root):
    name=entry['path'].upper()
    if name not in required and not(name.startswith('AUDIO/') and name.endswith('.WAV')) and not(name.startswith('DATA/') and name.endswith('.TR4')):continue
    path=assets/name;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(disc.read(entry['sector'],entry['size']));found.add(name)
  finally:disc.file.close()
  if not required.issubset(found):raise ValueError('Missing original assets')
  from tr4_assets import config
  config.ROOT=stage;config.EXE=exe
  from tr4_assets import export_runtime,export_viewer,export_menu
  export_runtime.export();export_viewer.export();export_menu.main()
  levels=json.loads((stage/'analysis/menu-assets.json').read_text())['levels']
  for entry in levels:
   level=Path(entry['asset']).stem
   destination=stage/'build' if entry['script']==1 else stage/f"build/levels/{entry['script']}"
   destination.mkdir(parents=True,exist_ok=True)
   if entry['script']!=1:
    print(f"Importing {entry['script']}: {entry['name']}",flush=True)
    export_runtime.export(level,destination);export_viewer.export(level,out=destination)
   scene=load(assets/f'DATA/{level}.TR4');raw=exe.read_bytes()
   export_hair(scene,destination/'hair.bv4',raw,young=level in ('ANGKOR1','ANG_RACE'))
   export_lit_models(scene,destination,raw)
   from tr4_water import export as export_water
   export_water(scene,destination/'water.bv4',raw)
  packed=(assets/'DATA/CUTSEQ.PAK').read_bytes();archive=zlib.decompress(packed[4:])
  if len(archive)!=struct.unpack_from('<I',packed)[0]:raise ValueError('Invalid cutscene archive')
  (stage/'build/cutscenes.bv4').write_bytes(archive)
  records=[]
  for source,directory in ((stage/'build',output/'NATIVE'),(assets/'AUDIO',output/'AUDIO'),(assets/'DATA',output/'DATA')):
   for path in source.rglob('*'):
    if not path.is_file():continue
    target=directory/path.relative_to(source);target.parent.mkdir(parents=True,exist_ok=True)
    if target.exists() and not manifest.exists() and target.read_bytes()!=path.read_bytes():raise ValueError('Unmanaged native asset: '+str(target))
    shutil.copyfile(path,target)
    records.append(dict(path=target.relative_to(output).as_posix(),size=target.stat().st_size,sha256=hashlib.sha256(target.read_bytes()).hexdigest()))
  for name in ('SCRIPT.DAT','ENGLISH.DAT'):
   source=assets/name;target=output/name
   if target.exists() and target.read_bytes()!=source.read_bytes():raise ValueError('Modified script/language asset: '+str(target))
   shutil.copyfile(source,target)
   records.append(dict(path=name,size=target.stat().st_size,sha256=hashlib.sha256(target.read_bytes()).hexdigest()))
  manifest.write_text(json.dumps(dict(scope='angkor-playable',authority_sha256=AUTHORITY,files=records),indent=2)+'\n')
 print(f'Imported {len(records)} native Angkor assets and audio files')
if __name__=='__main__':main()
