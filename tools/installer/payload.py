"""Files owned by setup, shared by fresh installs and runtime updates."""
from pathlib import Path
import shutil

from importers.shared.manifest import Cancelled, check_cancel, load
from importers.tr1.common import generated_sine
from importers.tr1.levels import VERSION as ASSET_VERSION

RUNTIME_FILES = ['TombRaiderBeyond.exe', 'TRCustomImport.exe', 'openxr_loader.dll', 'OPENXR-LICENSE.txt', 'SDL3.dll', 'SDL3-LICENSE.txt']


def _verify_bundle(base, files, edition, label, cancel):
    try:
        manifest = load(base, edition=edition, cancel=cancel)
        if {entry['path'] for entry in manifest['files']} != set(files):
            raise ValueError('Unexpected bundle contents')
    except Cancelled:
        raise
    except (OSError, ValueError) as error:
        raise ValueError(f'Invalid bundled {label} file: {error}') from error


def bundled_ub_files(payload, cancel=None):
    """Only setup-owned UB assets may be replaced; never saves or user data."""
    base = Path(payload)/'Source/TR1/UB'
    if not base.exists():
        return []  # Development payloads may omit the optional expansion.
    from importers.tr1.unfinished_business import LEVELS as UB_LEVELS, PICTURES as UB_PICTURES
    files = [f'DATA/{n}.TBL' for n in UB_LEVELS] + [f'DATA/{n}.PCX' for n in UB_PICTURES]
    files += [f'Original/DATA/{n}.TUB' for n in UB_LEVELS] + [f'Original/DATA/{n}.PCX' for n in UB_PICTURES]
    _verify_bundle(base, files, 'UB', 'Unfinished Business', cancel)
    return ['Source/TR1/UB/'+name for name in files + ['import-manifest.json']]


def bundled_campaign_files(payload, cancel=None):
    files = bundled_ub_files(payload, cancel)
    base = Path(payload)/'Source/TR2/GM'
    if base.exists():
        from importers.tr2.golden_mask import FILES
        _verify_bundle(base, FILES, 'GM', 'Golden Mask', cancel)
        files += ['Source/TR2/GM/'+name for name in FILES + ['import-manifest.json']]
    base = Path(payload)/'Source/TR4/TTE'
    if base.exists():
        from importers.tr4.times_files import FILES as TTE_FILES
        _verify_bundle(base, TTE_FILES, 'TTE', 'The Times Exclusive', cancel)
        files += ['Source/TR4/TTE/'+name for name in TTE_FILES + ['import-manifest.json']]
    return files


def install_bundled_campaign(destination, payload, cancel=None):
    files = bundled_campaign_files(payload, cancel)
    for name in files:
        check_cancel(cancel)
        target = Path(destination)/name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(Path(payload)/name, target)
    bundled_campaign_directories(destination, files)
    return files


def bundled_campaign_directories(destination, files):
    for prefix, folders in [('Source/TR1/UB/', ('SAVES', 'AUDIO', 'FMV')),
                            ('Source/TR2/GM/', ('SAVES',)),
                            ('Source/TR4/TTE/', ('SAVES',))]:
        if any(name.startswith(prefix) for name in files):
            for folder in folders:
                (Path(destination)/prefix/folder).mkdir(parents=True, exist_ok=True)


def stage_runtime(stage, payload, cancel):
    for name in RUNTIME_FILES:
        check_cancel(cancel)
        shutil.copy2(payload/name, stage/name)
    campaigns = install_bundled_campaign(stage, payload, cancel)
    (stage/'sine.bin').write_bytes(generated_sine())
    return RUNTIME_FILES + ['sine.bin'] + campaigns
