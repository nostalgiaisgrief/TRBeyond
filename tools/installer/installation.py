"""Prepare one portable tree for all selected sources, then publish it once."""
import json
from pathlib import Path
import shutil

from importers.shared.manifest import check_cancel
from importers.shared.staging import publish_new, staging
from importers.tr1 import dos, ps1
from importers.tr1.dos import dos_source_kind
from .layout import create_source_directories
from .payload import ASSET_VERSION, stage_runtime
from .update import update_installation

SPACE_PER_SOURCE_GIB = 3


def inspect_source(kind, selected):
    if kind == 'ps1':
        return ps1.inspect(selected)
    return dos.inspect(kind, selected)


def install_sources(selections, destination, payload, progress=lambda value, text: None, cancel=None):
    return _install_sources(selections, destination, payload, progress, cancel, grouped=True)


def _install_sources(selections, destination, payload, progress, cancel, *, grouped):
    selections = list(selections)
    if not selections or any(kind not in ('cue', 'gog', 'ps1') for kind, _ in selections):
        raise ValueError('Select at least one supported game source.')
    editions = ['PS1' if kind == 'ps1' else 'DOS' for kind, _ in selections]
    if len(set(editions)) != len(editions):
        raise ValueError('Select only one original copy for each source.')
    destination = Path(destination).resolve()
    if destination.exists() and (not destination.is_dir() or any(destination.iterdir())):
        raise ValueError('Choose a new or empty installation folder.')
    plans = []
    for kind, selected in selections:
        check_cancel(cancel)
        plans.append(inspect_source(kind, selected))
    check_cancel(cancel)
    destination.parent.mkdir(parents=True, exist_ok=True)
    space = SPACE_PER_SOURCE_GIB * len(editions)
    if shutil.disk_usage(destination.parent).free < space * 1024**3:
        raise ValueError(f'At least {space} GB of free space is required.')
    with staging(destination, '.trb-setup-') as stage:
        create_source_directories(stage, editions)
        stage_runtime(stage, Path(payload).resolve(), cancel)
        for index, (edition, plan) in enumerate(zip(editions, plans)):
            check_cancel(cancel)
            importer = ps1 if edition == 'PS1' else dos

            def report(value, text, index=index, edition=edition):
                progress((index + value/100) * 95/len(editions), f'{edition}: {text}')

            importer.import_assets(plan, stage/'Source/TR1'/edition, report if grouped else progress, cancel)
            if grouped:
                report(100, 'Installation complete')
        (stage/'trb-install.json').write_text(json.dumps(dict(
            format=2, asset_format=ASSET_VERSION, portable=True, sources=editions)))
        (stage/'Config/TR1/settings.ini').write_text('[Display]\npreset=Optimal\n')
        publish_new(stage, destination, cancel, allow_empty=True)
    progress(100, 'Installation complete')
    return destination


def install(kind, selected, destination, payload, progress=lambda value, text: None, cancel=None):
    if kind == 'update':
        return update_installation(selected, payload, progress, cancel)
    return _install_sources([(kind, selected)], destination, payload, progress, cancel, grouped=False)
