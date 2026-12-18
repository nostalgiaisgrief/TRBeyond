"""Compatibility entry point for importers.tr3.ps1."""
from importers.tr3.ps1 import (
    Image, SampleBank, check_cancel, convert, decode, digest, extract_media, file_record,
    import_assets, inventory, load, main, music, parse_cue_tracks, picture, publish_assets,
    publish_new, rebuild_levels, staging, unpack_raw, wav_bytes, write_manifest
)


if __name__ == '__main__':
    main()
