#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""(BLN-1) The site's Sounds page: every preset's instruments heard one at a time, and every voice of each layer.

  tools/make_sounds.py OUT_DIR

Renders in the host simulator (build/host/amb_host_bln: the release's twelve recipes, as the FM-1 and the emulator
have them; built here first with host/build_host.sh, so it's this source's) and writes OUT_DIR:

  index.html        the page (web/bln1_sounds.html)
  sounds.json       what it plays: the presets, their voices, the clips
  audio/*.mp3       the clips (ffmpeg, LAME): each preset's mix and its six parts alone (the other five muted on the
                    Arrangement page, white 1 and 3-7), and each layer's voices in turn on one preset

Each clip is brought to the same peak (-1 dBFS), so a quiet part can be heard; the page says so. A part under -55 dB
before that counts as silent in that preset (shown as not playing). Needs a C compiler and ffmpeg; takes about a
minute. tools/make_pages.py calls it for the site (skipped without ffmpeg: no Sounds page then)."""
import concurrent.futures as cf
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
HOST = SRC / "build" / "host" / "amb_host_bln"

# the Arrangement page's mutes, in the engine's order (their bits in "expect mutes"): white 1 and 3-7 (w0, w2..w6).
# White 2 (w1) is the Play page's synth, off here
PARTS = [("chord", "Chord", "w0"), ("pings", "Pings", "w2"), ("bass", "Bass", "w3"),
         ("kick", "Kick", "w4"), ("hats", "Hats", "w5"), ("noise", "Noise", "w6")]
# the layers' voices: the page whose ALGORITHM steps them, the parts heard, the preset they're heard on
LAYERS = [("chord", "Chord", "ENV", ("chord",), "Dunkel"),
          ("pings", "Pings", "ARP", ("pings",), "Tresor"),
          ("bass", "Bass", "LFO", ("bass",), "Stahl"),
          ("kit", "Drum kit", "SEQ", ("kick", "hats"), "Raster")]
SETTLE_MS, PART_MS, MIX_MS, VOICE_MS = 12000, 8000, 12000, 6000
SILENT_DB = -55.0


def run(cmd, **kw):
    return subprocess.run(cmd, check=True, capture_output=True, text=True, **kw)


def info():
    """the recipes and voices, from the engine itself (host/sound_info.c)"""
    exe = SRC / "build" / "host" / "sound_info"
    exe.parent.mkdir(parents=True, exist_ok=True)
    run([os.environ.get("CC", "cc"), "-O1", "-std=c99", "-D_DEFAULT_SOURCE", "-DEN_HOST", "-DBLN1_CUES=0",
         "-I" + str(SRC / "firmware/src"), "-I" + str(SRC / "firmware/src/dsp"), "-I" + str(SRC / "build/gen"),
         "-o", str(exe), str(SRC / "host/sound_info.c"), str(SRC / "firmware/src/dsp/amb.c"), "-lm"])
    return json.loads(run([str(exe)]).stdout)


def manual_rows():
    """the MANUAL's Berlin presets table: name -> (style, after, tempo and key)"""
    rows = {}
    for line in (SRC / "docs" / "MANUAL.md").read_text(encoding="utf-8").splitlines():
        m = re.match(r"\| \*\*(\w+)\*\*(?: \(Berlin \d\))? \| (.+?) \| (.+?) \| (.+?) \|$", line)
        if m:
            rows[m[1]] = (m[2], re.sub(r"\*(.+?)\*", r"\1", m[3]), m[4])
    return rows


def mutes(keep):
    """script lines: the Arrangement page, every part but KEEP muted, back to HOME"""
    out, bits = ["tap SEL", "wait 300"], 0
    for k, (part, _, key) in enumerate(PARTS):
        if part not in keep:
            out += [f"tapkey {key}", "wait 100"]
            bits |= 1 << k
    return out + ["wait 200", f"expect mutes {bits}", "tap HOME", "wait 300"]


def load(i):
    """script lines: recipe I playing. The slots hold the first eight; the rest come from the set Berlin 2, as on an
    FM-1 (sets/berlin-2.bln1: recipes 8.. in its pieces 0..)"""
    if i < 8:
        return ["wait 1500", f"piece {i}", "wait 1500", f"expect piece {i}"]
    return ["wait 1500", "tap PLAY", "wait 300", f"setin {SRC / 'sets' / 'berlin-2.bln1'}", "wait 500", "tap PLAY",
            f"piece {i - 8}", "wait 1500", f"expect piece {i - 8}"]


def render(job):
    """one clip: (name, script lines) -> its WAV's path in the job's own directory"""
    name, lines, work = job
    d = Path(work) / name
    d.mkdir()
    (d / "s.amb").write_text("\n".join(lines) + "\n")
    r = subprocess.run([str(HOST), str(d / "s.amb"), str(d)], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(f"{name}: the simulator failed:\n{r.stdout[-2000:]}{r.stderr[-2000:]}")
    return name, d / "c.wav"


def encode(name, wav, out):
    """the clip's peak (dB) before the gain, and its mp3 at -1 dBFS"""
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(wav), "-af", "volumedetect", "-f", "null", "-"],
                       capture_output=True, text=True)
    peak = float(re.search(r"max_volume: (-?[\d.]+|-inf) dB", r.stderr)[1].replace("-inf", "-200"))
    gain = min(-1.0 - peak, 40.0)
    run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", str(wav), "-af", f"volume={gain:.2f}dB,"
         "afade=t=in:d=0.05,areverse,afade=t=in:d=0.4,areverse", "-codec:a", "libmp3lame", "-b:a", "96k",
         str(out / "audio" / f"{name}.mp3")])
    return peak


def main(out):
    out = Path(out)
    if not shutil.which("ffmpeg"):
        raise SystemExit("make_sounds.py: needs ffmpeg")
    subprocess.run(["sh", "host/build_host.sh"], cwd=SRC, check=True, stdout=subprocess.DEVNULL)   # this source's
    data = info()
    names = [r["name"] for r in data["recipes"]]
    jobs = []
    for i, r in enumerate(data["recipes"]):
        head = load(i)
        jobs.append((f"{i:02d}-mix", head + [f"wait {SETTLE_MS}", "wav c.wav", f"wait {MIX_MS}", "wavstop"]))
        for part, _, _ in PARTS:
            jobs.append((f"{i:02d}-{part}", head + mutes((part,)) + [f"wait {SETTLE_MS}", "wav c.wav",
                                                                     f"wait {PART_MS}", "wavstop"]))
    for layer, _, page, keep, on in LAYERS:
        i = names.index(on)
        p = data["params"][layer]
        n = len(data["voices"][layer])
        cur = data["voices"][layer].index(data["recipes"][i][layer])
        for v in range(n):
            step = (v - cur) % n
            turn = [f"turn ALGO {step} 50", "wait 300"] if step else []
            jobs.append((f"voice-{layer}-{v}", load(i) + [f"tap {page}", "wait 300"]
                         + turn + [f"expect par{p} {data['first'][layer] + v}"] + mutes(keep)
                         + [f"wait {SETTLE_MS}", "wav c.wav", f"wait {VOICE_MS}", "wavstop"]))
    if out.exists():
        shutil.rmtree(out)
    (out / "audio").mkdir(parents=True)
    peaks = {}
    with tempfile.TemporaryDirectory() as work, cf.ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        wavs = list(pool.map(render, [(n, l, work) for n, l in jobs]))
        for (name, wav), peak in zip(wavs, pool.map(lambda w: encode(w[0], w[1], out), wavs)):
            peaks[name] = peak
    rows = manual_rows()
    presets = []
    for i, r in enumerate(data["recipes"]):
        style, after, tempo = rows.get(r["name"], ("", "", ""))
        presets.append({"name": r["name"], "style": style, "after": after, "tempo": tempo, "set": "Berlin 1" if i < 8
                        else "Berlin 2", "mix": f"audio/{i:02d}-mix.mp3",
                        "parts": [{"part": part, "label": label,
                                   "voice": {"chord": r["chord"], "pings": r["pings"], "bass": r["bass"],
                                             "kick": r["kit"], "hats": r["kit"], "noise": r["noise"]}[part],
                                   "clip": f"audio/{i:02d}-{part}.mp3",
                                   "silent": peaks[f"{i:02d}-{part}"] < SILENT_DB} for part, label, _ in PARTS]})
    layers = [{"layer": layer, "label": label, "on": on,
               "voices": [{"name": v, "clip": f"audio/voice-{layer}-{k}.mp3",
                           "used": [r["name"] for r in data["recipes"] if r[layer] == v]}
                          for k, v in enumerate(data["voices"][layer])]} for layer, label, _, _, on in LAYERS]
    (out / "sounds.json").write_text(json.dumps({"presets": presets, "layers": layers}, indent=1), encoding="utf-8")
    shutil.copy(SRC / "web" / "bln1_sounds.html", out / "index.html")
    size = sum(f.stat().st_size for f in (out / "audio").iterdir())
    print(f"sounds: {out}: {len(jobs)} clips, {size // 1024} KiB")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
