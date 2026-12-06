"""Import the owned Angkor Wat assets; independent of the title manifest.

Original loader layouts: 476470 (level), 451510 (script), 4516c0 (opcodes).
Only data/constants are imported. Original executable code is never packaged.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import shutil
import struct

from import_tr4_title import AUTHORITY, Image, exe_data, export_geometry, export_scene, import_stage
from tr4_scene import load


def gameflow(script, raw):
    table = 56 + script[10]*2 + struct.unpack_from('<H', script, 12)[0]
    base = table + script[9]*2
    begin, end = struct.unpack_from('<2H', script, table+2)
    record = script[base+begin:base+end]
    dispatch = struct.unpack('<19I', exe_data(raw, 0x451720, 76))
    pos = 0
    commands = []
    while pos < len(record):
        opcode = record[pos]
        pos += 1
        if opcode == 0x83:
            break
        if 0x93 <= opcode <= 0xd9:
            size = 14
        elif 0x80 <= opcode <= 0x92:
            target = dispatch[opcode-0x80]
            size = {0x4516df: 1, 0x4516e2: 3, 0x4516e7: 4,
                    0x4516ec: 5, 0x4516f4: 5, 0x4516f9: 9, 0x4516fe: 25}.get(target, 2)
        else:
            raise ValueError('Unknown script opcode')
        payload = record[pos:pos+size]
        if len(payload) != size:
            raise ValueError('Truncated script command')
        commands.append(dict(opcode=opcode, payload=payload.hex()))
        pos += size
    if pos != len(record) or record[-1] != 0x83:
        raise ValueError('Unexpected first-level script boundary')
    level = next(c for c in commands if c['opcode'] == 0x81)
    label, flags, file_id, music = struct.unpack('<BHBB', bytes.fromhex(level['payload']))
    names = 56 + script[10]*2
    offset = names + struct.unpack_from('<H', script, 56+file_id*2)[0]
    name = script[offset:script.index(0, offset)].decode('ascii').replace('\\', '/')
    if name != 'DATA/ANGKOR1':
        raise ValueError('New Game does not select Angkor Wat')
    return dict(script_level=1, asset=name+'.TR4', label=label, flags=flags,
                ambient_track=music, commands=commands)


def import_angkor(iso, exe, output):
    raw = exe.read_bytes()
    if hashlib.sha256(raw).hexdigest() != AUTHORITY:
        raise ValueError('Unsupported authority executable')
    if output.exists():
        previous = json.loads((output/'import-manifest.json').read_text())
        if previous.get('scope') != 'angkor-wat':
            raise ValueError('Not an Angkor Wat import')
        for entry in previous['files']:
            path = (output/entry['path']).resolve()
            if not path.is_relative_to(output) or hashlib.sha256(path.read_bytes()).hexdigest() != entry['sha256']:
                raise ValueError('Existing Angkor asset modified; refusing overwrite')
    required = {'DATA/ANGKOR1.TR4', 'SCRIPT.DAT', 'ENGLISH.DAT'}
    with import_stage() as stage:
        disc = Image(iso, 2048)
        found = set()
        try:
            for entry in disc.walk(*disc.root):
                name = entry['path'].upper()
                if name not in required:
                    continue
                path = stage/name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(disc.read(entry['sector'], entry['size']))
                found.add(name)
        finally:
            disc.file.close()
        if found != required:
            raise ValueError('Missing Angkor Wat assets')
        scene = load(stage/'DATA/ANGKOR1.TR4')
        flow = gameflow((stage/'SCRIPT.DAT').read_bytes(), raw)
        cache = stage/'CACHE'
        cache.mkdir()
        export_geometry(scene, cache/'geometry.bin', raw)
        export_scene(scene, cache/'scene.bin')
        # Keep authored animation records unchanged, suitable for native loading.
        with (cache/'animation.bin').open('wb') as f:
            f.write(b'T4A2')
            for key in ('animations', 'states', 'dispatches', 'commands', 'frames'):
                data = scene['arrays'][key]
                f.write(struct.pack('<I', len(data)))
                f.write(data)
            lara=next(model for model in scene['moveables'] if model[0]==0)
            f.write(scene['arrays']['bones'][lara[3]*4:lara[3]*4+224])
        report = dict(gameflow=flow, rooms=len(scene['rooms']), items=len(scene['items']),
                      animations=len(scene['arrays']['animations'])//40,
                      player=next(item for item in scene['items'] if item[0] == 0),
                      object_counts=dict(sorted(Counter(item[0] for item in scene['items']).items())),
                      moveables=scene['moveables'], ai_markers=len(scene['ai_markers'])//24,
                      flyby_cameras=len(scene['flybys'])//40,
                      authority_sha256=AUTHORITY,
                      status='Asset and static-geometry foundation; gameplay not yet integrated')
        (cache/'level.json').write_text(json.dumps(report, indent=2)+'\n')
        files = [dict(path=p.relative_to(stage).as_posix(), size=p.stat().st_size,
                      sha256=hashlib.sha256(p.read_bytes()).hexdigest())
                 for p in sorted(stage.rglob('*')) if p.is_file()]
        (stage/'import-manifest.json').write_text(json.dumps(dict(game='TR4', format=1,
            scope='angkor-wat', authority_sha256=AUTHORITY, files=files), indent=2)+'\n')
        output.mkdir(parents=True, exist_ok=True)
        for p in stage.rglob('*'):
            if p.is_file():
                target = output/p.relative_to(stage)
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(p, target)
    print(f'Imported Angkor Wat: {report["rooms"]} rooms, {report["items"]} items, {report["animations"]} animations')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--iso', type=Path, required=True)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=Path('Source/TR4/PC/LEVELS/ANGKOR1'))
    args = parser.parse_args()
    import_angkor(args.iso.resolve(), args.exe.resolve(), args.output.resolve())
