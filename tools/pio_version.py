"""PlatformIO pre-script: firmware version from FW_VERSION or git describe."""

import os
import subprocess

Import("env")  # noqa: F821  (provided by PlatformIO)


def _version() -> str:
    version = os.environ.get("FW_VERSION")
    if version:
        return version.lstrip("v")
    try:
        out = subprocess.run(
            ["git", "describe", "--tags", "--always", "--dirty"],
            capture_output=True,
            text=True,
            check=True,
            cwd=env.subst("$PROJECT_DIR"),  # noqa: F821
        ).stdout.strip()
        return out.lstrip("v") or "0.0.0-dev"
    except (OSError, subprocess.CalledProcessError):
        return "0.0.0-dev"


env.Append(CPPDEFINES=[("FW_VERSION", f'\\"{_version()}\\"')])  # noqa: F821
