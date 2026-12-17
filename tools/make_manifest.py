#!/usr/bin/env python3
"""Collects a compiled image for a release: the factory image (first flash,
over USB), the update image (over the air) and the manifest that the update
entity of the devices reads.

    python3 tools/make_manifest.py <image> <version> <output directory>

<image> is a file of esphome/builds without its extension. The manifest has
the format of ESPHome's http_request update platform.
"""

import hashlib
import json
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RELEASES = "https://github.com/Elwinmage/reef-colorimeter/releases"


def main(image: str, version: str, outdir: str) -> int:
    out = Path(outdir)
    out.mkdir(parents=True, exist_ok=True)
    # The image that was compiled last
    found = None
    for build in (ROOT / "esphome" / "builds" / ".esphome" / "build").glob("*/"):
        factory = list(build.glob(".pioenvs/*/firmware.factory.bin")) + list(build.glob("build/firmware.factory.bin"))
        ota = list(build.glob(".pioenvs/*/firmware.ota.bin")) + list(build.glob("build/firmware.ota.bin"))
        if factory and ota and (found is None or factory[0].stat().st_mtime > found[0].stat().st_mtime):
            found = (factory[0], ota[0])
    if found is None:
        print("no compiled image found under esphome/builds/.esphome/build", file=sys.stderr)
        return 1
    factory, ota = found
    factory_name = f"reef-colorimeter-{image}.factory.bin"
    ota_name = f"reef-colorimeter-{image}.ota.bin"
    shutil.copy(factory, out / factory_name)
    shutil.copy(ota, out / ota_name)
    manifest = {
        "name": "Reef colorimeter",
        "version": version,
        "home_assistant_domain": "esphome",
        "new_install_prompt_erase": False,
        "builds": [
            {
                "chipFamily": "ESP32-S3",
                "ota": {
                    "path": f"{RELEASES}/download/v{version}/{ota_name}",
                    "md5": hashlib.md5((out / ota_name).read_bytes()).hexdigest(),
                    "summary": f"Reef colorimeter {version}",
                    "release_url": f"{RELEASES}/tag/v{version}",
                },
                "parts": [{"path": f"{RELEASES}/download/v{version}/{factory_name}", "offset": 0}],
            }
        ],
    }
    (out / f"manifest-{image}.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"{factory_name}, {ota_name}, manifest-{image}.json written to {out}")
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 4:
        print(__doc__, file=sys.stderr)
        sys.exit(2)
    sys.exit(main(*sys.argv[1:]))
