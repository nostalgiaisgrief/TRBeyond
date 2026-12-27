"""PC Lost Artifact disc import. Keep the original files separate from base TR3."""
import argparse
from pathlib import Path
import struct

from importers.shared.cue import parse_cue_tracks
from importers.shared.disc import Image
from importers.shared.manifest import check_cancel, digest, load, record, write_manifest
from importers.shared.staging import publish_new, staging


SCRIPT = 'DATA/TRTLA.DAT'
LEVELS = {'HOUSE', 'SCOTLAND', 'WILLSDEN', 'CHUNNEL', 'UNDERSEA', 'ZOO', 'SLINC'}
PICTURES = {'HOUSE', 'HIGHLAND', 'WILLARD', 'CHUNNEL', 'UNDERSEA', 'ZOO', 'SLINC',
            'TITLEUK', 'LEGAL', 'THEEND', 'THEEND2'}
REQUIRED = ({SCRIPT, 'DATA/MAIN.SFX', 'AUDIO/CDAUDIO.WAD', 'FMV/LOGO.RPL', 'DATA/TITLE.TR2'}
            | {f'DATA/{name}.TR2' for name in LEVELS}
            | {f'PIX/{name}.BMP' for name in PICTURES}
            | {f'PIX/CREDIT{i:02}.BMP' for i in range(1, 10)})


def catalog(data):
    """Read the authored order, including the house at index zero."""
    if len(data) < 390 or struct.unpack_from('<I', data)[0] != 3:
        raise ValueError('Invalid Lost Artifact gameflow header')
    pos = 390
    tables = []
    for offset in (326, 328, 330, 332, 326):
        count = struct.unpack_from('<H', data, offset)[0]
        if count > 256 or pos + 2 * (count + 1) > len(data):
            raise ValueError('Invalid gameflow table size')
        *starts, size = struct.unpack_from(f'<{count + 1}H', data, pos)
        pos += 2 * (count + 1)
        if pos + size > len(data):
            raise ValueError('Truncated gameflow table')
        block = bytes(b ^ 0xa6 for b in data[pos:pos + size])
        pos += size
        strings = []
        for start in starts:
            end = block.find(b'\0', start)
            if end <= start:
                raise ValueError('Invalid gameflow string')
            strings.append(block[start:end].decode('cp1252'))
        tables.append(strings)
    names, pictures, _, _, files = tables
    paths = [name.replace('\\', '/').upper() for name in files]
    images = [name.replace('\\', '/').upper() for name in pictures]
    if (len(paths) != len(LEVELS) or paths[0] != 'DATA/HOUSE.TR2'
            or set(paths) != {f'DATA/{name}.TR2' for name in LEVELS}
            or len(images) != len(paths) or not set(images) <= REQUIRED):
        raise ValueError('Unexpected Lost Artifact level catalog')
    return [dict(name=name, file=file, picture=picture)
            for name, file, picture in zip(names, paths, images)]


def verify(root, cancel=None):
    root = Path(root)
    manifest = load(root, game='TR3', platform='PC', campaign='TLA', cancel=cancel)
    if {item['path'] for item in manifest['files']} != REQUIRED:
        raise ValueError('Incomplete Lost Artifact inventory')
    if manifest.get('levels') != catalog((root / SCRIPT).read_bytes()):
        raise ValueError('Lost Artifact catalog does not match the original script')
    return manifest


def import_assets(cue, output, cancel=None):
    cue, output = Path(cue).resolve(), Path(output).resolve()
    if output.exists():
        raise ValueError('Destination already exists. Verify it or choose another directory.')
    track, = parse_cue_tracks(cue, 1, ('MODE2/2352', 'MODE1/2352', 'MODE1/2048'))
    mode = 2 if track['kind'] == 'MODE2/2352' else 1
    disc = Image(track['file'], track['width'], track['begin'], mode)
    disc.length = track['end']
    try:
        entries = {}
        for entry in disc.walk(*disc.root):
            check_cancel(cancel)
            name = entry['path'].upper()
            if name not in REQUIRED:
                continue
            if name in entries or not entry['size']:
                raise ValueError(f'Duplicate or empty asset: {name}')
            entries[name] = entry
        missing = REQUIRED - entries.keys()
        if missing:
            raise ValueError('Missing Lost Artifact assets: ' + ', '.join(sorted(missing)))
        script = entries[SCRIPT]
        if script['size'] > 1024 * 1024:
            raise ValueError('Unexpected gameflow size')
        levels = catalog(disc.read(script['sector'], script['size']))
        sources = [dict(name=p.name, size=p.stat().st_size, sha256=digest(p, cancel))
                   for p in (cue, track['file'])]
        with staging(output, '.tr3-tla-') as stage:
            records = []
            for name, entry in entries.items():
                path = stage / name
                path.parent.mkdir(exist_ok=True)
                with path.open('xb') as stream:
                    # Stream the large audio bank in whole logical sectors.
                    for offset in range(0, entry['size'], 1024 * 1024):
                        check_cancel(cancel)
                        size = min(1024 * 1024, entry['size'] - offset)
                        stream.write(disc.read(entry['sector'] + offset // 2048, size))
                if name.endswith('.TR2'):
                    with path.open('rb') as stream:
                        if stream.read(4) != b'\x38\x00\x18\xff':
                            raise ValueError(f'Unexpected PC level header: {name}')
                records.append(record(stage, path, cancel, sector=entry['sector']))
            manifest = dict(campaign='TLA', label=disc.label, sources=sources,
                            levels=levels, files=records)
            write_manifest(stage, manifest, 'TR3', 'PC', cancel=cancel)
            publish_new(stage, output, cancel)
            return manifest
    finally:
        disc.file.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument('--cue', type=Path)
    source.add_argument('--verify', action='store_true')
    parser.add_argument('--output', type=Path, default=Path('Source/TR3/TLA'))
    args = parser.parse_args()
    try:
        result = verify(args.output) if args.verify else import_assets(args.cue, args.output)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(f"Verified {len(result['files'])} Lost Artifact assets in {args.output}")
    for level in result['levels']:
        print(level['file'], level['name'])
