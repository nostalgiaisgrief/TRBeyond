"""Compatibility entry point for importers.tr2.movies."""
from importers.tr2.movies import (
    check_cancel, convert, digest, main, prepare, publish_assets, record, safe_path,
    staging, startup_movies
)


if __name__ == '__main__':
    main()
