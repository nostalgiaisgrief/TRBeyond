"""Compatibility entry points for TR1 PS1 extraction and portable setup."""
from importers.tr1.ps1 import MOVIES, PICTURES, import_assets, inspect


def install(selected, destination, payload, progress, cancel):
    from installer.installation import install as install_source
    return install_source('ps1', selected, destination, payload, progress, cancel)
