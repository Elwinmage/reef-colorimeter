"""PlatformIO pre-script: root certificates for GitHub (OTA, catalog) and Home Assistant."""

import sys
from pathlib import Path

Import("env")  # noqa: F821  (provided by PlatformIO)

ROOT = Path(env.subst("$PROJECT_DIR"))  # noqa: F821
sys.path.insert(0, str(ROOT / "tools"))

from embed import write_ca_header

write_ca_header(ROOT / "src" / "generated" / "ca_roots.h")
