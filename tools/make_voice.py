#!/usr/bin/env python3
"""Short spoken sentences kept in the firmware, for a device that talks
without Home Assistant: "Nitrate is ready for the measurement".

    python3 tools/make_voice.py

Writes one MP3 clip per parameter and per language in esphome/voice/<lang>/
and the package esphome/packages/voice-<lang>.yaml that plays them at the end
of the reaction timers. The clips are made with espeak-ng and ffmpeg, which
must be installed. For a nicer voice, replace the clips with your own (same
names, mono, 16 kHz): the package only needs the files.
"""

import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RAW = "https://raw.githubusercontent.com/Elwinmage/reef-colorimeter/main/esphome/voice"

# label of the test (its parameter in capitals) -> how it is said
NAMES = {
    "fr": {"NO3": "Nitrate", "NO2": "Nitrite", "PO4": "Phosphate", "I": "Iode", "KH": "K H", "CA": "Calcium",
           "MG": "Magnésium", "NH4": "Ammoniaque", "K": "Potassium", "SR": "Strontium", "FE": "Fer", "SI": "Silicate",
           "PH": "P H", "CU": "Cuivre"},
    "en": {"NO3": "Nitrate", "NO2": "Nitrite", "PO4": "Phosphate", "I": "Iodine", "KH": "K H", "CA": "Calcium",
           "MG": "Magnesium", "NH4": "Ammonia", "K": "Potassium", "SR": "Strontium", "FE": "Iron", "SI": "Silicate",
           "PH": "P H", "CU": "Copper"},
}
SENTENCE = {"fr": "{name}, prêt pour la mesure.", "en": "{name} is ready for the measurement."}
OTHER = {"fr": "Un test est prêt pour la mesure.", "en": "A test is ready for the measurement."}
VOICE = {"fr": "fr", "en": "en-gb"}

PACKAGE = '''# Voice without Home Assistant ({lang}): at the end of a reaction timer the
# device says which test is ready, with short sentences kept in the firmware
# (about {size} kB). Needs the speaker (this package includes speaker.yaml).
# Written by tools/make_voice.py; the clips are in esphome/voice/{lang}.
substitutions:
  # Where the clips are: a folder next to the YAML, or a link
  voice_dir: {raw}/{lang}

packages:
  speaker: !include speaker.yaml

media_player:
  - id: !extend voice
    files:
{files}

script:
  - id: say_ready
    mode: restart
    parameters:
      label: string
    then:
      # after the melody
      - delay: 2500ms
      - lambda: |-
          if (!id(colorimeter).sound_enabled()) return;
          const audio::AudioFile *clip = id(voice_other);
{choices}
          id(voice).play_file(clip, true, false);

reef_colorimeter:
  on_timer_finished:
    - then:
        - script.execute:
            id: say_ready
            label: !lambda "return label;"
  on_timer_reminder:
    - then:
        - script.execute:
            id: say_ready
            label: !lambda "return label;"
'''


def speak(text: str, voice: str, out: Path) -> None:
    with tempfile.TemporaryDirectory() as tmp:
        wav = Path(tmp) / "clip.wav"
        subprocess.run(["espeak-ng", "-v", voice, "-s", "150", "-w", str(wav), text], check=True)
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(wav), "-ar", "16000", "-ac", "1",
                        "-af", "apad=pad_dur=0.2", "-c:a", "libmp3lame", "-b:a", "32k", str(out)], check=True)


def main() -> int:
    for lang, names in NAMES.items():
        folder = ROOT / "esphome" / "voice" / lang
        folder.mkdir(parents=True, exist_ok=True)
        clips = {"other": OTHER[lang]}
        clips.update({label.lower(): SENTENCE[lang].format(name=name) for label, name in names.items()})
        for stem, text in clips.items():
            speak(text, VOICE[lang], folder / f"{stem}.mp3")
        size = sum(f.stat().st_size for f in folder.glob("*.mp3")) // 1024
        files = "\n".join(f"      - id: voice_{stem}\n        file: ${{voice_dir}}/{stem}.mp3" for stem in clips)
        choices = "\n".join(f'          if (label == "{label}") clip = id(voice_{label.lower()});' for label in names)
        package = PACKAGE.format(lang=lang, size=size, raw=RAW, files=files, choices=choices)
        (ROOT / "esphome" / "packages" / f"voice-{lang}.yaml").write_text(package, encoding="utf-8")
        print(f"{lang}: {len(clips)} clips, {size} kB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
