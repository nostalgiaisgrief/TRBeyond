"""Read-only source inspection and reproducible ISO asset import for TR5."""
import hashlib
import json
from pathlib import Path
from importers.shared.disc import Image

ROOT = Path(__file__).resolve().parents[3]
EXPECTED = '0c283efe3812277d47bafaec5afbb0fa32e20e0c8bdda68464d499d443a74d83'


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=2) + '\n', encoding='utf-8')


class Disc(Image):
    """Chronicles uses the Joliet directory when available."""
    def __init__(self, path):
        super().__init__(path, 2048, joliet=True)
