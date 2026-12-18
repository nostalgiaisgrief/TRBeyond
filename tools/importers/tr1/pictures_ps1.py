"""TR1 uses the complete 384x256 image with an RNC2 header."""
from pathlib import Path
from importers.shared.ps1.pictures import crc16, tbi, unpack, unpack_raw


def convert(source, destination):
    raw = unpack(Path(source).read_bytes())
    Path(destination).write_bytes(tbi(raw, 384, 256))
