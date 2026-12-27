"""Prepare The Times Exclusive from the local PC reference directory."""
import argparse
from pathlib import Path

from importers.tr4.times import prepare


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--bundle', action='store_true', help='Reject unrelated files in a setup payload')
    args = parser.parse_args()
    prepare(args.source, args.destination, bundle=args.bundle)
