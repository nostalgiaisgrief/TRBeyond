"""Convert original RPL movies to a lossless, streamable runtime cache.
Requires PyAV (FFmpeg bindings) only during preparation, never at runtime.
"""
import argparse
from pathlib import Path
from importers.shared.staging import staging, replace_files
from importers.shared.movies import convert, ps1_frame_rate


def prepare_movies(root, cancel=None):
    movies = sorted((root / 'FMV').glob('*.RPL'))
    if not movies:
        raise ValueError('No FMV/*.RPL files found')
    with staging(root) as stage:
        targets = []
        for source in movies:
            name = source.with_suffix('.bmv').relative_to(root).as_posix()
            convert(source, stage/name, cancel=cancel)
            targets.append(name)
        replace_files(stage, root, targets, cancel=cancel)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('assets', type=Path)
    args = parser.parse_args()
    prepare_movies(args.assets)
