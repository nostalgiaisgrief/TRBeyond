"""PS1 CUE/BIN import. Raw XA movie sectors retain interleaved audio/video."""
from pathlib import Path
import shutil
from importers.shared.manifest import check_cancel, inventory, write_manifest
from .common import LEVELS, cue_tracks
from importers.shared.audio import extract_cd_audio
from importers.shared.ps1.sectors import extract_media
from importers.shared.disc import Image
from .levels_ps1 import convert_level
from .pictures_ps1 import convert as convert_picture
from importers.shared.movies import convert as convert_movie

MOVIES=('CAFE','CANYON','CORELOGO','END','LIFT','MANSION','PRISON','PYRAMID','SNOW','VISION')
PICTURES={'AMERTIT':'TITLEH','END':'END','CRED':'CRED1'}

def inspect(selected):
    tracks=cue_tracks(Path(selected).resolve(),True);track=tracks[0]
    disc=Image(track['file'],2352,track['begin'],2)
    try:
        entries={e['path'].upper():e for e in disc.walk(*disc.root)}
        required=[f'PSXDATA/{name}.PSX' for name in LEVELS]+[f'FMV/{name}.FMV' for name in MOVIES]+[f'DELDATA/{name}.RAW' for name in PICTURES]
        if any(name not in entries for name in required):raise ValueError('The disc is missing required PS1 game data.')
        for name in required:
            e=entries[name]
            if track['begin']+(e['sector']+(e['size']+2047)//2048)*2352>track['end']:raise ValueError('File extends beyond PS1 data track')
        return dict(kind='ps1',tracks=tracks,entries={name:entries[name] for name in required})
    finally:disc.file.close()


def import_assets(plan, source, progress, cancel=None):
    for folder in ('PSXDATA', 'DELDATA', 'FMV', 'AUDIO'):
        (source/'Original'/folder).mkdir(parents=True, exist_ok=True)
    track=plan['tracks'][0];disc=Image(track['file'],2352,track['begin'],2)
    try:
        for index,(name,entry) in enumerate(plan['entries'].items()):
            check_cancel(cancel);progress(5+15*index/len(plan['entries']),f'Extracting {name}')
            target=source/'Original'/name
            if name.startswith('FMV/'):
                extract_media(disc.file, track, entry, target, lambda: check_cancel(cancel))
            else:target.write_bytes(disc.read(entry['sector'],entry['size']))
    finally:disc.file.close()
    for index,name in enumerate(LEVELS):
        check_cancel(cancel);progress(20+20*index/len(LEVELS),f'Converting PS1 level {name}')
        convert_level(source/'Original/PSXDATA'/f'{name}.PSX',source/'DATA'/f'{name}.TBL')
    for name,target in PICTURES.items():convert_picture(source/'Original/DELDATA'/f'{name}.RAW',source/'DATA'/f'{target}.tbi')
    for index,track in enumerate(plan['tracks'][1:]):
        check_cancel(cancel);progress(40+10*index/56,f'Preparing PS1 audio {track["number"]:02}')
        target=source/'AUDIO'/f'cd{track["number"]:02}.wav'
        extract_cd_audio(track, target, lambda: check_cancel(cancel))
        shutil.copy2(target,source/'Original/AUDIO'/target.name)
    for index,name in enumerate(MOVIES):
        check_cancel(cancel);progress(50+40*index/len(MOVIES),f'Converting PS1 movie {name}')
        convert_movie(source/'Original/FMV'/f'{name}.FMV',source/'FMV'/f'{name}.bmv',cancel=cancel)
    progress(92, 'Verifying PS1 assets')
    write_manifest(source, dict(format=2, asset_format=1, converter=1, edition='PS1',
                                input_kind='cue', files=inventory(source, cancel)),
                   'TR1', 'PS1', cancel=cancel)
