"""Compatibility entry point for importers.tr4.angkor."""
from importers.tr4.angkor import (
    AUTHORITY, Counter, Image, check_cancel, exe_data, export_geometry, export_scene,
    gameflow, import_angkor, inventory, load, main, publish_assets, staging
)


if __name__ == '__main__':
    main()
