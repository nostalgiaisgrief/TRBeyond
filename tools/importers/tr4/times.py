"""Prepare the English PC Times campaign independently of retail TR4."""
import hashlib
from pathlib import Path
import shutil
import struct
import zlib

from importers.shared.executable import exe_data
from importers.shared.manifest import check_cancel, inventory
from importers.shared.staging import publish_assets, staging
from .assets import export_runtime, export_viewer
from .edition import TIMES
from .playable import export_lit_models
from .scene import load
from .times_files import FILES, ORIGINALS, TRACKS
from .title import export_hair
from .water import export as export_water


def catalog(root, raw):
    script = (root/'SCRIPT.DAT').read_bytes()
    lang = (root/'ENGLISH.DAT').read_bytes()
    strings = 12 + 2 * sum(struct.unpack_from('<3H', lang))
    if script[9:11] != b'\x03\x03':
        raise ValueError('Expected Times title, office and level')
    names = 56 + 2 * script[10]
    table = names + struct.unpack_from('<H', script, 12)[0]
    base = table + 2 * script[9]
    offsets = (*struct.unpack_from('<3H', script, table), struct.unpack_from('<H', script, 14)[0])
    # The Times executable dispatches at 4516ca. The retail table is 16 bytes later.
    dispatch = struct.unpack('<19I', exe_data(raw, 0x451710, 76))
    sizes = {0x4516d1: 1, 0x4516d4: 3, 0x4516d9: 4, 0x4516de: 5,
             0x4516e6: 5, 0x4516eb: 9, 0x4516f0: 25}
    entries = []
    for index, expected in enumerate(('TITLE', 'OFFICE', 'TIMES')):
        record = script[base + offsets[index]:base + offsets[index + 1]]
        pos = speed = 0
        clips = []
        while pos < len(record) - 1:
            op = record[pos]
            pos += 1
            if 0x93 <= op <= 0xd9:
                size = 14
            elif 0x80 <= op <= 0x92 and dispatch[op-0x80] in sizes:
                size = sizes[dispatch[op-0x80]]
            else:
                raise ValueError('Unexpected Times script command')
            if op == 0x8b:
                speed = struct.unpack_from('<b', record, pos)[0]
            if 0x84 <= op <= 0x87:
                clips.append(record[pos])
            if op == (0x82 if index == 0 else 0x81):
                break
            pos += size
        else:
            raise ValueError('Missing Times level command')
        if pos + size != len(record) - 1 or record[-1] != 0x83:
            raise ValueError('Invalid Times script boundary')
        file_id, music = record[-3:-1]
        if file_id >= script[10]:
            raise ValueError('Unknown Times file index')
        start = names + struct.unpack_from('<H', script, 56 + 2*file_id)[0]
        asset = script[start:script.index(0, start, table)].decode('ascii').replace('\\', '/') + '.TR4'
        if asset != f'DATA/{expected}.TR4':
            raise ValueError('Wrong Times campaign order')
        entry = dict(script=index, asset=asset, music=music, clips=clips, uv_speed=speed)
        if index:
            label = record[pos]
            at = strings + struct.unpack_from('<H', lang, 12 + 2*label)[0]
            entry['name'] = bytes(c ^ 0xa5 for c in lang[at:lang.index(0, at)]).decode('ascii')
            entry['label'] = label
        entries.append(entry)
    return entries


def unpack(path):
    data = path.read_bytes()
    size, = struct.unpack_from('<I', data)
    stream = zlib.decompressobj()
    body = stream.decompress(data[4:], 16*1024*1024)
    if not stream.eof or len(body) != size or stream.unused_data:
        raise ValueError(f'Invalid Times archive: {path.name}')
    return body


def prepare(source, destination, cancel=None, *, bundle=False):
    source, destination = Path(source), Path(destination)
    check_cancel(cancel)
    raw = (source/'tomb4.exe').read_bytes()
    if hashlib.sha256(raw).hexdigest() != TIMES.sha256:
        raise ValueError('Expected the original PC Times executable')
    candidates = [p for p in (source, *source.iterdir()) if (p/'DATA/TIMES.TR4').is_file()]
    if len(candidates) != 1:
        raise ValueError('Expected one installed Times game folder')
    if bundle and destination.exists():
        allowed = set(FILES) | {'import-manifest.json'}
        for p in destination.rglob('*'):
            if p.is_symlink() or p.is_junction() or (p.is_file() and p.relative_to(destination).as_posix() not in allowed):
                raise ValueError(f'Unexpected file in Times setup payload: {p}')
    with staging(destination) as stage:
        for name in ORIGINALS:
            check_cancel(cancel)
            target = stage/name
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(candidates[0]/name, target)
        for track, name in TRACKS.items():
            actual = exe_data(raw, TIMES.audio + 64*track, 64).split(b'\0')[0].decode('ascii')
            with (stage/'AUDIO'/name).open('rb') as audio:
                header = audio.read(12)
            if actual.upper() != name or header[:4] != b'RIFF' or header[8:] != b'WAVE':
                raise ValueError(f'Invalid Times audio track {track}')
        entries = catalog(stage, raw)
        native = stage/'NATIVE'
        native.mkdir()
        if len(unpack(stage/'DATA/UKLOGO.PAK')) != 512*256*3 or (stage/'UK.BMP').read_bytes()[:2] != b'BM':
            raise ValueError('Invalid Times startup image')
        archive = unpack(stage/'DATA/CUTSEQ.PAK')
        for entry in entries:
            for clip in entry['clips']:
                offset, length = struct.unpack_from('<II', archive, 8*clip)
                if not length or offset + length > len(archive):
                    raise ValueError(f'Missing Times cutscene {clip}')
        (native/'cutscenes.bv4').write_bytes(archive)
        for entry in entries:
            check_cancel(cancel)
            index = entry['script']
            out = native if index < 2 else native/'levels'/str(index)
            level = Path(entry['asset']).stem
            scene = load(stage/entry['asset'])
            entry.update(rooms=len(scene['rooms']), items=len(scene['items']))
            export_viewer.export(level, 'angkor.bv4' if index else 'title.bv4', out,
                                 assets=stage, speed=entry['uv_speed'])
            if index:
                # TTE 473706 requests 44,598 bytes for Office sample 1 but
                # only 44,528 are decoded. Retain the source pending playback review.
                entry['sound_cache'] = level != 'OFFICE'
                export_runtime.export(level, out, assets=stage, raw=raw, edition=TIMES,
                                      include_sound=entry['sound_cache'])
                export_hair(scene, out/'hair.bv4', raw, atan_address=TIMES.atan)
                export_lit_models(scene, out, raw)
                export_water(scene, out/'water.bv4', raw, trig_address=TIMES.trig)
        records = inventory(stage, cancel)
        if {r['path'] for r in records} != set(FILES):
            raise ValueError('Incomplete Times asset set')
        manifest = dict(format=1, edition='TTE', authority_sha256=TIMES.sha256,
                        gameflow=entries, tracks=TRACKS, files=records)
        publish_assets(stage, destination, manifest, 'TR4', 'PC', cancel=cancel)
