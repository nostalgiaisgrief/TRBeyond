"""Recognise existing installations and replace only setup-owned files."""
import json
from pathlib import Path
import shutil

from importers.shared.manifest import check_cancel
from importers.shared.staging import replace_files, staging
from .layout import migration_transaction
from .payload import ASSET_VERSION, RUNTIME_FILES, stage_runtime


def inspect_installation(selected):
    destination = Path(selected).expanduser().resolve()
    if not destination.is_dir():
        raise ValueError('Choose an existing Tomb Raider Beyond installation folder.')
    marker = destination / 'trb-install.json'
    recognized = any((destination / name).is_file() for name in ('TombRaiderBeyond.exe', 'Tomb Raider Beyond.exe'))
    if marker.is_file():
        try:
            info = json.loads(marker.read_text())
            recognized = recognized or (isinstance(info, dict) and info.get('format') in (1, 2) and info.get('portable') is True)
        except (ValueError, UnicodeError):
            pass
    if not recognized:
        raise ValueError('This folder is not recognized as a Tomb Raider Beyond installation.')
    return destination


def update_installation(selected, payload, progress=lambda value, text: None, cancel=None):
    destination = inspect_installation(selected)
    check_cancel(cancel)
    with migration_transaction(destination):
        return _update_installation(destination, payload, progress, cancel)


def _update_installation(selected, payload, progress=lambda value, text: None, cancel=None):
    """Replace only owned runtime files; roll back replacements on failure."""
    destination = inspect_installation(selected)
    marker = destination/'trb-install.json'
    try:
        info = json.loads(marker.read_text())
    except (OSError, ValueError) as error:
        raise ValueError('This asset-format milestone requires a fresh installation.') from error
    if info.get('asset_format') != ASSET_VERSION:
        raise ValueError('This asset-format milestone requires a fresh installation.')
    payload = Path(payload).resolve()
    check_cancel(cancel)
    for name in RUNTIME_FILES:
        if not (payload / name).is_file():
            raise ValueError(f'Missing installer runtime file: {name}')
    # Keep existing shortcuts working without leaving an obsolete game binary.
    legacy_name = 'Tomb Raider Beyond.exe'
    with staging(destination, '.trb-update-') as stage:
        (stage / 'new').mkdir()
        progress(10, 'Preparing runtime update')
        replacements = stage_runtime(stage/'new', payload, cancel)
        if (destination / legacy_name).exists():
            replacements.append(legacy_name)
            shutil.copy2(payload / 'TombRaiderBeyond.exe', stage / 'new' / legacy_name)
        directories = [p.relative_to(stage/'new').as_posix()
                       for p in (stage/'new').rglob('*') if p.is_dir()]
        try:
            replace_files(stage/'new', destination, replacements, directories=directories,
                          cancel=cancel, progress=lambda i, name: progress(
                              30 + i*65//len(replacements), f'Updating {name}'))
        except PermissionError as error:
            raise ValueError('Cannot replace runtime files. Close Tomb Raider Beyond and try again.') from error
        progress(100, 'Update complete')
        return destination
