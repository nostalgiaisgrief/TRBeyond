"""TR1 DOS disc and Steam/GOG source inspection and asset preparation."""
from pathlib import Path
import shutil
import struct

from importers.shared.audio import decode_audio as decode_stereo, extract_cd_audio
from importers.shared.disc import Image
from importers.shared.manifest import check_cancel, inventory, write_manifest
from importers.shared.movies import convert
from .common import LEVELS, cue_tracks
from .levels import convert_level, VERSION as ASSET_VERSION

MOVIES = ['CAFE', 'CANYON', 'CORE', 'END', 'ESCAPE', 'LIFT', 'MANSION',
          'PRISON', 'PYRAMID', 'SNOW', 'VISION']
PICTURES = ['TITLEH', 'END', 'CRED1', 'CRED2', 'CRED3', 'EIDOSPC']


def dos_source_kind(selected):
    path = Path(selected)
    if path.suffix.lower() == '.cue':
        return 'cue'
    if path.name.lower() == 'game.gog':
        return 'gog'
    raise ValueError('Select a DOS CUE file or GAME.GOG for DOS / Steam / GOG.')


def inspect(kind, selected):
    selected = Path(selected).resolve()
    tracks, music = [], []
    if kind == 'cue':
        tracks = cue_tracks(selected)
        t = tracks[0]
        image, width, offset = t['file'], t['width'], t['begin']
    elif kind == 'gog':
        folder = selected.parent if selected.is_file() else selected
        files = {p.name.lower(): p for p in folder.iterdir() if p.is_file()}
        image = files.get('game.gog')
        if not image:
            raise ValueError('Choose the installation folder containing GAME.GOG.')
        for n in range(2, 11):
            path = next((files.get(f'{n:02}{ext}') for ext in ('.mp3', '.ogg', '.wav') if f'{n:02}{ext}' in files), None)
            if not path:
                raise ValueError(f'Missing music track {n:02}.mp3 (or .ogg/.wav) beside GAME.GOG.')
            music.append(path)
        with image.open('rb') as f:
            f.seek(16*2352+16)
            width = 2352 if f.read(7) == b'\x01CD001\x01' else 2048
        offset = 0
    else:
        raise ValueError('Unsupported source selection.')
    disc = Image(image, width, offset)
    try:
        entries = {e['path'].upper(): e for e in disc.walk(*disc.root)}
        required = [f'DATA/{n}.PHD' for n in LEVELS] + [f'DATA/{n}.PCX' for n in PICTURES] + [f'FMV/{n}.RPL' for n in MOVIES]
        missing = [n for n in required if n not in entries]
        if missing:
            raise ValueError('Missing required PC assets: ' + ', '.join(missing))
        for name in LEVELS:
            e = entries[f'DATA/{name}.PHD']
            if disc.read(e['sector'], 4) != struct.pack('<I', 32):
                raise ValueError(f'{name} is not a supported PC level.')
        chosen = {n: entries[n] for n in required}
    finally:
        disc.file.close()
    return dict(kind=kind, image=image, width=width, offset=offset, entries=chosen, tracks=tracks, music=music)


def decode_audio(source, destination, cancel=None):
    decode_stereo(source, destination, lambda: check_cancel(cancel))


def import_assets(plan, source, progress, cancel=None):
    for folder in ('DATA', 'FMV', 'AUDIO'):
        (source/'Original'/folder).mkdir(parents=True, exist_ok=True)
    kind = plan['kind']
    disc = Image(plan['image'], plan['width'], plan['offset'])
    try:
        for n, (name, entry) in enumerate(plan['entries'].items()):
            check_cancel(cancel)
            progress(5 + 20*n/len(plan['entries']), f'Extracting {name}')
            (source/'Original'/name).write_bytes(disc.read(entry['sector'], entry['size']))
    finally:
        disc.file.close()
    for index, name in enumerate(LEVELS):
        check_cancel(cancel)
        progress(25 + 5*index/len(LEVELS), f'Converting level {name}')
        convert_level(source/'Original'/'DATA'/f'{name}.PHD', source/'DATA'/f'{name}.TBL')
    for name in PICTURES:
        shutil.copy2(source/'Original'/'DATA'/f'{name}.PCX', source/'DATA'/f'{name}.PCX')
    for n in range(2, 11):
        check_cancel(cancel); progress(30 + (n-2)*2, f'Preparing music track {n:02}')
        out = source/'AUDIO'/f'cd{n:02}.wav'
        if kind == 'gog':
            original = source/'Original'/'AUDIO'/plan['music'][n-2].name
            shutil.copy2(plan['music'][n-2], original)
            decode_audio(original, out, cancel)
        else:
            track = plan['tracks'][n-1]
            extract_cd_audio(track, out, lambda: check_cancel(cancel))
            shutil.copy2(out, source/'Original'/'AUDIO'/out.name)
    for n, name in enumerate(MOVIES):
        check_cancel(cancel); progress(48+n*4, f'Converting movie {name} ({n+1}/{len(MOVIES)})')
        convert(source/'Original'/'FMV'/f'{name}.RPL', source/'FMV'/f'{name}.bmv', cancel=cancel)
    check_cancel(cancel); progress(94, 'Verifying imported files')
    write_manifest(source, dict(edition='DOS', input_kind=kind, format=2,
                                asset_format=ASSET_VERSION, converter=1,
                                files=inventory(source, cancel)), 'TR1', 'DOS', cancel=cancel)
