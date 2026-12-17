"""PlatformIO pre-script: embeds web/index.html, gzipped, into the firmware."""

import sys
from pathlib import Path

Import("env")  # noqa: F821  (provided by PlatformIO)

ROOT = Path(env.subst("$PROJECT_DIR"))  # noqa: F821
sys.path.insert(0, str(ROOT / "tools"))

from embed import write_web_header

write_web_header(
    ROOT / "web" / "index.html", ROOT / "src" / "generated" / "web_index.h"
)
