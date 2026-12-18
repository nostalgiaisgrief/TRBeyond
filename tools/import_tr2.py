"""Compatibility entry point for importers.tr2.pc."""
from importers.tr2.pc import (
    AUTHORITY_SHA256, Image, REQUIRED, check_cancel, digest, exe_data, executable_tables,
    extract_cd_audio, file_record, import_assets, load, main, math_tables, parse_cue_tracks,
    publish_new, staging, verify, write_manifest
)


if __name__ == '__main__':
    main()
