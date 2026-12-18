"""Import the reference TR2 PC CD without modifying its media or an existing import.

Usage: python tools/import_tr2.py --cue disc.cue --output Source/TR2/PC
Original RPL movies are retained; playback caches can be prepared separately.
"""
import argparse
import hashlib
from pathlib import Path
from importers.shared.manifest import check_cancel, digest, load, record as file_record, write_manifest
from importers.shared.staging import publish_new, staging

from importers.shared.audio import extract_cd_audio
from importers.shared.cue import parse_cue_tracks
from importers.shared.disc import Image
from importers.shared.executable import exe_data
from .math_tables import tables as math_tables

AUTHORITY_SHA256 = 'fd9c91d14d54540b3e00c9bedafeef9e4ddb1e9542adc9f29170c7f19b1a657b'
REQUIRED = {'DATA/TITLE.TR2', 'DATA/TITLE.PCX', 'DATA/TOMBPC.DAT', 'DATA/MAIN.SFX'}


def executable_tables(exe):
    raw = Path(exe).read_bytes()
    if hashlib.sha256(raw).hexdigest() != AUTHORITY_SHA256:
        raise ValueError('Unsupported authority executable revision.')
    result = {}
    for name, address, length in [('sine.bin', 0x468ddc, 2050), ('atan.bin', 0x467db8, 4130)]:
        result[name] = exe_data(raw, address, length)
    return result


def verify(root, cancel=None):
    return load(Path(root), game='TR2', format=1, cancel=cancel)


def import_assets(cue, exe=None, output=None, cancel=None):
    if output is None:raise ValueError('An output directory is required')
    cue, output = Path(cue).resolve(), Path(output).resolve()
    exe=Path(exe).resolve() if exe is not None else None
    # Never replace a user's existing asset tree, including on partial failure.
    if output.exists():
        raise ValueError('Destination already exists; verify it or choose a new destination.')
    tables = math_tables()
    tracks = parse_cue_tracks(cue, 61, ('MODE1/2352',))
    # The legacy exe argument is accepted for callers, but is never read.
    inputs = [cue] + sorted({t['file'] for t in tracks})
    sources = [{'name': p.name, 'size': p.stat().st_size, 'sha256': digest(p, cancel)} for p in inputs]
    output.parent.mkdir(parents=True, exist_ok=True)
    with staging(output, '.tr2-import-') as stage:
        records = []

        def record(path, kind, **extra):
            records.append(file_record(stage, path, cancel, kind=kind, **extra))

        first = tracks[0]
        disc = Image(first['file'], first['width'], first['begin'])
        # Bound ISO directory/file reads to the data track, not the entire BIN.
        disc.length = first['end']
        try:
            entries = list(disc.walk(*disc.root))
            names = set()
            for entry in entries:
                name = entry['path'].upper()
                if not (name.startswith(('DATA/', 'FMV/')) or name in ('MAIN.SFX', 'TOMBPC.DAT')):
                    continue
                if '/' not in name:
                    name = 'DATA/' + name
                if name in names:
                    raise ValueError(f'Duplicate asset: {name}')
                names.add(name)
                path = stage/name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(disc.read(entry['sector'], entry['size']))
                record(path, 'original', disc_path=entry['path'], sector=entry['sector'])
            if not REQUIRED <= names or not any(n.startswith('FMV/') and n.endswith('.RPL') for n in names):
                raise ValueError('Required TR2 menu data or movies missing from disc.')
        finally:
            disc.file.close()
        for track in tracks[1:]:
            path = stage/'AUDIO'/f"track{track['number']:02}.wav"
            path.parent.mkdir(exist_ok=True)
            extract_cd_audio(track, path, lambda: check_cancel(cancel))
            record(path, 'cd-audio', track=track['number'], begin=track['begin'], end=track['end'])
        for name, content in tables.items():
            path = stage/name
            path.write_bytes(content)
            record(path, 'generated-math-table', authority_sha256=AUTHORITY_SHA256)
        manifest = dict(game='TR2', edition='PC', format=1, converter=1,
                        sources=sources, files=records)
        write_manifest(stage, manifest, 'TR2', 'PC', cancel=cancel)
        # Catch changed input media before publishing the staged directory.
        for path, source in zip(inputs, sources):
            if digest(path, cancel) != source['sha256']:
                raise ValueError('Input media changed during import.')
        publish_new(stage, output, cancel)
    return manifest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cue', type=Path)
    parser.add_argument('--exe', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--verify', action='store_true')
    args = parser.parse_args()
    if not args.verify and not args.cue:
        parser.error('--cue is required for importing')
    result = verify(args.output) if args.verify else import_assets(args.cue, args.exe, args.output)
    print(f"Verified {len(result['files'])} TR2 assets in {args.output}")
