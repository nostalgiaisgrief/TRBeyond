"""Compatibility entry point for importers.tr4.startup."""
from pathlib import Path
from importers.tr4.startup import (
    AUTHORITY, Image, check_cancel, exe_data, main, publish_assets, staging
)


if __name__ == '__main__':
    main(root=Path(__file__).resolve().parents[1])
