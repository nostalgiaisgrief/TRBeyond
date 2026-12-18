"""Compatibility entry point for importers.tr4.title."""
from importers.tr4.title import (
    AUTHORITY, Image, check_cancel, exe_data, export_animation, export_geometry,
    export_hair, export_lara, export_models, export_scene, import_title, lara_seams, load,
    main, normalize, publish_assets, room_light, room_normals, staging, static_prelight
)


if __name__ == '__main__':
    main()
