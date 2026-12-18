"""Compatibility entry point for importers.tr2.ps1."""
from importers.tr2.ps1 import (
    Image, add_levels, check_cancel, convert, digest, extract_cd_audio, extract_media,
    file_record, import_assets, inventory, main, parse_cue_tracks, prepare_levels,
    publish_assets, publish_new, staging, tbi, unpack_raw, verify, write_manifest
)


if __name__ == '__main__':
    main()
