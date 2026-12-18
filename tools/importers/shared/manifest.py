"""Versioned source inventories. Keep edition-specific metadata for older tools."""
import hashlib
import json
from pathlib import Path
import re

DEFAULT = 'import-manifest.json'


class Cancelled(ValueError):
    pass


def check_cancel(cancel):
    if cancel is not None and cancel.is_set():
        raise Cancelled('Installation cancelled. No installation was committed.')


def digest(path, cancel=None):
    check_cancel(cancel)
    with Path(path).open('rb') as stream:
        if cancel is None:
            return hashlib.file_digest(stream, 'sha256').hexdigest()
        result = hashlib.sha256()
        while block := stream.read(1024 * 1024):
            check_cancel(cancel)
            result.update(block)
        return result.hexdigest()


def safe_path(root, name):
    """Validate Windows components before using a manifest path for any I/O."""
    if not isinstance(name, str) or not name:
        raise ValueError('Missing asset path')
    path = Path(root)
    for part in name.split('/'):
        if (not part or part.rstrip(' .') != part or Path(part).is_reserved()
                or any(c in '<>:"\\|?*' or ord(c) < 32 for c in part)):
            raise ValueError(f'Unsafe asset path: {name}')
        path /= part
        if path.is_symlink() or path.is_junction():
            raise ValueError(f'Linked asset path: {name}')
    return path


def record(root, path, cancel=None, **metadata):
    name = path.relative_to(root).as_posix()
    path = safe_path(root, name)
    return dict(path=name, size=path.stat().st_size, sha256=digest(path, cancel), **metadata)


def inventory(root, cancel=None):
    return [record(root, p, cancel) for p in sorted(root.rglob('*')) if p.is_file()]


def index(manifest):
    if not isinstance(manifest, dict) or manifest.get('manifest_version', 1) != 1:
        raise ValueError('Unsupported import manifest version')
    files = manifest.get('files')
    if not isinstance(files, list):
        raise ValueError('Missing manifest inventory')
    entries = {}
    for item in files:
        if not isinstance(item, dict) or not isinstance(item.get('path'), str):
            raise ValueError('Invalid manifest entry')
        name = item['path']
        size = item.get('size', item.get('bytes'))
        if (name.casefold() in entries or type(size) is not int or size < 0
                or item.get('bytes', size) != size
                or not re.fullmatch('[0-9a-f]{64}', str(item.get('sha256', '')))):
            raise ValueError(f'Invalid or duplicate asset record: {name}')
        item['size'] = size
        entries[name.casefold()] = item
    return entries


def verify(root, manifest, cancel=None, *, names=None, skip=()):
    entries = index(manifest)
    for item in entries.values():
        name = item['path']
        path = safe_path(root, name)
        if name in skip or (names is not None and name not in names):
            continue
        if (not path.is_file() or path.stat().st_size != item['size']
                or digest(path, cancel) != item['sha256']):
            raise ValueError(f'Imported file failed verification: {name}')
    check_cancel(cancel)
    return manifest


def load(root, name=DEFAULT, *, cancel=None, skip=(), **expected):
    manifest = json.loads(safe_path(root, name).read_text(encoding='utf-8'))
    if not isinstance(manifest, dict) or any(manifest.get(k) != v for k, v in expected.items()):
        raise ValueError(f'Unexpected import manifest: {name}')
    return verify(root, manifest, cancel, skip=skip)


def write_manifest(root, manifest, game, platform, *, name=DEFAULT, cancel=None, names=None):
    """Only write into staging. Partial rebuilds verify retained files at load time."""
    manifest.update(game=game, platform=platform, manifest_version=1,
                    converter_version=manifest.get('converter', 1))
    verify(root, manifest, cancel, names=names)
    if game == 'TR1' or name == 'movie-cache-manifest.json':
        for item in manifest['files']:
            item['bytes'] = item['size']
    safe_path(root, name).write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    return manifest
