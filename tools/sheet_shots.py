#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""(BLN-1 0.1.1) Put the current screens into the cheat sheets: each sheet's pictures are inlined PNGs (data: URIs),
so they go stale when the screens change. This replaces each one, by its sheet and its place among the sheet's
pictures, with a fresh shot:

  sh host/build_host.sh
  build/host/amb_host_bln tests/listen/shots.amb build/shots          (the manual's, also copied to docs/img)
  build/host/amb_host_bln tests/listen/sheet_shots.amb build/sheetshots
  python3 tools/sheet_shots.py
  tools/make_cheatsheets.sh                                           (the PDFs and thumbs)

A sheet whose count of pictures no longer matches MAP fails, so a picture added or removed by hand is noticed."""
import base64
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
SHEETS = SRC / "docs" / "cheatsheets"
S = "build/sheetshots/"     # sheet_shots.amb's
D = "docs/img/"             # the manual's

MAP = {
    "bass": [S + "bass.png", S + "bass-voice.png", S + "bass-fm.png", S + "bass-density-20.png", S + "bass-density-65.png"],
    "chord-voice": [S + "chord-filter.png", S + "chord-fm.png", S + "chord-lfo.png"],
    "chords": [S + "chords.png"],
    "drums": [S + "drums.png", S + "kick.png", S + "hats.png", S + "pattern.png", S + "drums-hits-55.png"],
    "noise": [S + "noise.png", S + "noise-voice.png", S + "noise-lfo.png"],
    "play": [D + "screen-play.png", D + "screen-play2.png", D + "screen-play3.png"],
    "pings": [S + "pings.png", S + "pings-voice.png", S + "pings-fm.png"],
    "screen": [D + "screen-spectrum.png"],
    "songs": [D + "screen-set.png", S + "song.png", D + "screen-song-intro.png", D + "screen-arrangement-song.png"],
    "space": [D + "screen-hold.png"],
    "variety": [S + "form.png", S + "motion-20.png", S + "motion-55.png", S + "chord-lfo.png", D + "screen-lock.png"],
}
IMG = re.compile(r'(<img src="data:image/(?:png|jpeg);base64,)[A-Za-z0-9+/=]+(")')


def main():
    bad = 0
    for name, shots in MAP.items():
        page = SHEETS / f"{name}.html"
        s = page.read_text(encoding="utf-8")
        n = len(IMG.findall(s))
        if n != len(shots):
            print(f"sheet_shots: {name}.html has {n} pictures, MAP {len(shots)}")
            bad = 1
            continue
        it = iter(shots)
        s = IMG.sub(lambda m: m.group(1) + base64.b64encode((SRC / next(it)).read_bytes()).decode() + m.group(2), s)
        page.write_text(s, encoding="utf-8")
        print(f"sheet_shots: {name}.html, {n} pictures")
    sys.exit(bad)


if __name__ == "__main__":
    main()
