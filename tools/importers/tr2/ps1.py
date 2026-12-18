"""Installer-callable TR2 PS1 import. Originals are retained without PC substitution.

import_assets(cue, output, progress=None, cancel=None, movies=True) publishes
atomically to a NEW destination. progress receives (phase, current, total).
cancel may be a threading.Event. No original executable is required.
"""
import argparse
from pathlib import Path

from importers.shared.manifest import check_cancel, digest, inventory, record as file_record, write_manifest
from importers.shared.staging import publish_assets, publish_new, staging
from importers.shared.cue import parse_cue_tracks
from importers.shared.disc import Image
from .pc import verify
from importers.shared.audio import extract_cd_audio
from importers.shared.ps1.pictures import tbi, unpack_raw
from importers.shared.ps1.sectors import extract_media
from importers.shared.movies import convert
from .levels_ps1 import prepare_levels


def import_assets(cue, output, progress=None, cancel=None, movies=True):
    cue, output = Path(cue).resolve(), Path(output).resolve()
    if output.exists():
        raise ValueError('Destination already exists; verify it or choose a new destination.')
    def report(phase, current=0, total=0):
        check_cancel(cancel)
        if progress is not None:
            progress(phase, current, total)
            check_cancel(cancel)
    tracks = parse_cue_tracks(cue, 61, ('MODE2/2352',))
    inputs = [cue] + sorted({t['file'] for t in tracks})
    sources = []
    for i, path in enumerate(inputs):
        report('Verifying disc', i, len(inputs))
        sources.append(dict(name=path.name, size=path.stat().st_size, sha256=digest(path, cancel)))
    output.parent.mkdir(parents=True, exist_ok=True)
    with staging(output, '.tr2-ps1-import-') as stage:
        records = []

        def record(path, kind):
            records.append(file_record(stage, path, cancel, kind=kind))

        first = tracks[0]
        disc = Image(first['file'], first['width'], first['begin'], mode=2)
        disc.length = first['end']
        try:
            entries = list(disc.walk(*disc.root))
            names = {e['path'].upper() for e in entries}
            if not {'DATA/TOMBPSX.DAT', 'DATA/TITLE.PSX'} <= names:
                raise ValueError('Not a supported Tomb Raider II PS1 disc')
            for i, entry in enumerate(entries):
                report('Extracting originals', i, len(entries))
                name = entry['path'].upper()
                path = stage/'Original'/name
                if not path.resolve().is_relative_to((stage/'Original').resolve()):
                    raise ValueError('Unsafe disc path')
                path.parent.mkdir(parents=True, exist_ok=True)
                if name.endswith('.FMV'):
                    extract_media(disc.file, first, entry, path)
                else:
                    data = disc.read(entry['sector'], entry['size'])
                    path.write_bytes(data)
                record(path, 'original')
                if name.endswith('.RAW') and name.startswith(('PIX/', 'PIXUS/')) and name!='PIX/WARNING.RAW':
                    raw=unpack_raw(data)
                    # Original PS1 display uploads rows 8..247 of the 384x256 image.
                    picture=stage/'Pictures'/Path(name).with_suffix('.tbi')
                    picture.parent.mkdir(parents=True,exist_ok=True)
                    picture.write_bytes(tbi(raw[384*8*2:384*248*2], 384, 240))
                    record(picture,'picture')
        finally:
            disc.file.close()
        for i, track in enumerate(tracks[1:]):
            report('Extracting music and speech', i, 60)
            path=stage/'AUDIO'/f"track{track['number']:02}.wav"
            path.parent.mkdir(exist_ok=True)
            extract_cd_audio(track, path, lambda: report('Extracting music and speech', i, 60))
            record(path,'cd-audio')
        movie_files=sorted((stage/'Original'/'FMV').glob('*.FMV'))
        if len(movie_files)!=8:raise ValueError('Expected eight TR2 movies')
        if movies:
            for i, source in enumerate(movie_files):
                report('Preparing movies',i,len(movie_files))
                target=stage/'FMV'/source.with_suffix('.bmv').name
                convert(source,target,cancel=cancel)
                record(target,'movie-cache')
        prepare_levels(stage/'Original',stage/'DATA',progress,cancel)
        for path in sorted((stage/'DATA').iterdir()):record(path,'level-runtime')
        for name in ('sine.bin','atan.bin'):record(stage/name,'executable-table')
        (stage/'levels.ready').write_bytes(b'TR2PS1L1')
        record(stage/'levels.ready','level-readiness')
        manifest=dict(game='TR2',edition='PS1',format=1,converter=3,
                      capabilities=dict(levels=True,music=True,fmv=bool(movies)),
                      sources=sources,files=records)
        report('Verifying import')
        write_manifest(stage, manifest, 'TR2', 'PS1', cancel=cancel)
        for path, source in zip(inputs,sources):
            report('Verifying inputs')
            if digest(path, cancel)!=source['sha256']:raise ValueError('Input media changed during import')
        report('Publishing import')
        publish_new(stage, output, cancel)
    return manifest


def add_levels(output,progress=None,cancel=None):
    """Prepare/rebuild verified generated levels, retaining originals and media."""
    output=Path(output).resolve();manifest=verify(output, cancel)
    if manifest.get('edition')!='PS1':raise ValueError('Expected a PS1 import')
    names=('DATA','sine.bin','atan.bin','levels.ready')
    owned={entry['path'] for entry in manifest['files']}
    for name in names:
        path=output/name
        files=list(path.rglob('*')) if path.is_dir() else [path]
        if any(f.is_file() and f.relative_to(output).as_posix() not in owned for f in files):raise ValueError('Unmanaged files in level destination')
    with staging(output, '.tr2-ps1-levels-') as stage:
        prepare_levels(output/'Original',stage/'DATA',progress,cancel)
        (stage/'levels.ready').write_bytes(b'TR2PS1L1')
        records = inventory(stage, cancel)
        for item in records:
            item['kind'] = ('level-readiness' if item['path'] == 'levels.ready' else
                            'level-runtime' if item['path'].startswith('DATA/') else 'executable-table')
        updated=dict(manifest);updated['files']=[e for e in manifest['files'] if e['path'] not in names and not e['path'].startswith('DATA/')]+records
        updated['capabilities']=dict(manifest['capabilities'],levels=True)
        updated['converter']=3
        publish_assets(stage, output, updated, 'TR2', 'PS1', cancel=cancel,
                       changed={item['path'] for item in records}, markers=('levels.ready',))
    return verify(output)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cue',type=Path)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--verify',action='store_true')
    parser.add_argument('--skip-movie-caches',action='store_true')
    parser.add_argument('--prepare-levels',action='store_true')
    args=parser.parse_args()
    if not args.verify and not args.prepare_levels and not args.cue:parser.error('--cue is required')
    progress=lambda phase,i,n: print(f'{phase}: {i}/{n}',flush=True)
    result=verify(args.output) if args.verify else add_levels(args.output,progress) if args.prepare_levels else import_assets(args.cue,args.output,movies=not args.skip_movie_caches,progress=progress)
    print(f"Verified {len(result['files'])} TR2 PS1 assets")
