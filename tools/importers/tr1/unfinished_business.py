"""Prepare the supplied Unfinished Business campaign for the setup payload."""
import argparse
import shutil
from pathlib import Path
from importers.shared.staging import publish_assets, staging
from importers.shared.manifest import check_cancel, inventory
from .levels import convert_level

LEVELS = ('EGYPT', 'CAT', 'END', 'END2')
PICTURES = ('TITLEH', 'CRED0')


def prepare(source, destination, cancel=None):
    source, destination = Path(source), Path(destination)
    originals = [f'{name}.TUB' for name in LEVELS] + [f'{name}.PCX' for name in PICTURES]
    for name in originals:
        if not (source/name).is_file():
            raise ValueError(f'Missing Unfinished Business file: {name}')
    with staging(destination) as stage:
        (stage/'DATA').mkdir()
        (stage/'Original/DATA').mkdir(parents=True)
        for name in originals:
            check_cancel(cancel)
            shutil.copyfile(source/name, stage/'Original/DATA'/name)
        for name in LEVELS:
            check_cancel(cancel)
            convert_level(source/f'{name}.TUB', stage/'DATA'/f'{name}.TBL')
        for name in PICTURES:
            shutil.copyfile(source/f'{name}.PCX', stage/'DATA'/f'{name}.PCX')
        publish_assets(stage, destination, dict(format=2, asset_format=1, edition='UB',
                       files=inventory(stage, cancel)), 'TR1', 'DOS', cancel=cancel,
                       directories=('SAVES', 'AUDIO', 'FMV'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    args = parser.parse_args()
    prepare(args.source, args.destination)
