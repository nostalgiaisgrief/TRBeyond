"""Compatibility entry point for importers.tr4.playable."""
from importers.tr4.playable import (
    AUTHORITY, Image, check_cancel, exe_data, export_hair, export_lara, export_lit_models,
    export_models, inventory, load, main, publish_assets, room_light, staging
)


if __name__ == '__main__':
    main()
