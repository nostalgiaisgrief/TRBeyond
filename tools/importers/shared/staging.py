"""Publish complete trees by rename and selected files with reversible replacements."""
from contextlib import contextmanager
import os
from pathlib import Path
import shutil
import uuid

from .manifest import DEFAULT, check_cancel, digest, load, safe_path, write_manifest


class RecoveryRequired(RuntimeError):
    """Keep the recovery directory intact if Windows prevented restoration."""


@contextmanager
def staging(destination, prefix='.trb-import-'):
    parent = Path(destination).resolve().parent
    parent.mkdir(parents=True, exist_ok=True)
    # Inherit the parent's Windows ACL and stay on the destination volume.
    if not prefix or Path(prefix).name != prefix:
        raise ValueError('Unsafe staging prefix')
    folder = parent / (prefix + uuid.uuid4().hex)
    folder.mkdir()
    try:
        yield folder
    finally:
        if folder.exists():
            if folder.resolve() != folder or folder.parent != parent:
                raise ValueError('Unsafe staging cleanup path')
            shutil.rmtree(folder)


def publish_new(stage, destination, cancel=None, *, allow_empty=False):
    check_cancel(cancel)
    empty = destination.exists()
    if empty:
        if not allow_empty:
            raise ValueError('Destination already exists')
        destination.rmdir()  # Fails if another process added anything.
    try:
        stage.rename(destination)
    except BaseException:
        if empty:
            destination.mkdir(exist_ok=True)
        raise


def replace_files(stage, root, names, *, cancel=None, progress=None, markers=(), directories=()):
    """Preflight every path. Hide readiness markers first and restore them last."""
    names = list(names)
    if len({n.casefold() for n in names}) != len(names):
        raise ValueError('Duplicate replacement')
    check_cancel(cancel)
    if root.is_symlink() or root.is_junction() or not root.is_dir():
        raise ValueError('Invalid installation directory')
    for name in names:
        target = safe_path(root, name)
        if not safe_path(stage, name).is_file() or (target.exists() and not target.is_file()):
            raise ValueError(f'Cannot replace file: {name}')
    for name in directories:
        safe_path(root, name)
    backup = root.parent / ('.trb-backup-' + uuid.uuid4().hex)
    backup.mkdir()
    changed, created = [], []
    keep = False

    def ensure(directory):
        if not directory.exists():
            ensure(directory.parent)
            directory.mkdir()
            created.append(directory)
        elif not directory.is_dir():
            raise ValueError(f'Not a directory: {directory}')

    try:
        for name in markers:
            if name in names and (root/name).exists():
                (backup/name).parent.mkdir(parents=True, exist_ok=True)
                os.replace(root/name, backup/name)
                changed.append(name)
        for directory in directories:
            ensure(root/directory)
        for i, name in enumerate(names):
            check_cancel(cancel)
            if progress:
                progress(i, name)
            check_cancel(cancel)
            target = safe_path(root, name)
            ensure(target.parent)
            if target.exists():
                (backup/name).parent.mkdir(parents=True, exist_ok=True)
                os.replace(target, backup/name)
                changed.append(name)
            os.replace(stage/name, target)
            if not (backup/name).exists():
                changed.append(name)
        check_cancel(cancel)
    except BaseException as error:
        failures = []
        for name in reversed(changed):
            if failures and name in markers:
                continue  # Never advertise incomplete data as ready.
            try:
                if (backup/name).exists():
                    os.replace(backup/name, root/name)
                else:
                    (root/name).unlink(missing_ok=True)
            except OSError as exc:
                failures.append(str(exc))
        for directory in reversed(created):
            try:
                directory.rmdir()
            except OSError:
                pass  # Never remove other files added while the transaction ran.
        if failures:
            keep = True
            raise RecoveryRequired(f'Rollback incomplete. Backups retained in {backup}: {failures}') from error
        raise
    finally:
        if not keep:
            shutil.rmtree(backup)


def publish_assets(stage, root, manifest, game, platform, *, name=DEFAULT,
                   cancel=None, markers=(), directories=(), changed=None, regenerate=False):
    """Publish an asset set without replacing unrelated files, settings or saves."""
    names = [item['path'] for item in manifest['files']
             if changed is None or item['path'] in changed]
    if changed is not None and set(names) != set(changed):
        raise ValueError('Missing staged asset record')
    write_manifest(stage, manifest, game, platform, name=name, cancel=cancel,
                   names=None if changed is None else set(names))
    if not root.exists():
        if changed is not None:
            raise ValueError('Missing base import')
        for directory in directories:
            safe_path(stage, directory).mkdir(parents=True, exist_ok=True)
        publish_new(stage, root, cancel)
        return
    owned = {}
    if safe_path(root, name).exists():
        # Regenerable caches can replace missing or stale derived files.
        previous = load(root, name, cancel=cancel, skip=set(names) if regenerate else ())
        for field in ('game', 'platform', 'edition', 'scope', 'source'):
            if field in previous and previous[field] != manifest.get(field):
                raise ValueError(f'Wrong {field} in {name}')
        owned = {item['path'].casefold(): item for item in previous['files']}
    if changed is not None:
        for item in manifest['files']:
            if item['path'] in changed:
                continue
            old = owned.get(item['path'].casefold())
            if not old or (old['size'], old['sha256']) != (item['size'], item['sha256']):
                raise ValueError(f"Unverified retained asset: {item['path']}")
    replacements = []
    for path in names:
        target = safe_path(root, path)
        if target.exists() and path.casefold() not in owned:
            if digest(target, cancel) != digest(stage/path, cancel):
                raise ValueError(f'Unmanaged asset: {path}')
            continue
        replacements.append(path)
    ordered = [p for p in replacements if p not in markers] + [name]
    ordered.extend(p for p in markers if p in replacements)
    replace_files(stage, root, ordered, cancel=cancel, markers=markers, directories=directories)
