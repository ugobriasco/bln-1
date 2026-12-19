#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the BLN-1 site for GitHub Pages (https://ugobriasco.github.io/bln-1/):

  index.html                  what BLN-1 is, and the ways in: try, install, manual, download, source
  img/                        screenshots (docs/img)
  emu/                        BLN-1 in the browser, the release's (build/emu, from web/emu/build.sh)
  emu/dev/                    (Ugo's, 2026-12-11) the emulator built from main (build/emu-dev; none: the release's
                              again, as right after a release); a switch at the top of both: Release or Dev
  words/                      the screen reader's words files (web/words, from firmware/words.tsv)
  install/index.html          the web installer (web/amb_installer.html, with fm1pkg.js, fm1ota.js and
                              the package's metadata inlined; Chrome or Edge, Web MIDI): the release's
  install/dev/index.html      (Ugo's, 2026-12-12) the same installer for main's dev firmware (BLN_DEV_PKG; none: the
                              release's again, as right after a release); a Release | Dev switch at the top of both
  sets/index.html             (1.5.0) the Sets page: back up, list, send, load, delete, download sets (web/bln1_sets.html,
                              with web/bln1sets.js, web/bln1container.js, (step 7b) bln1cues.js, bln1cuetables.js and bln1makeset.js beside it; Chrome or Edge, Web MIDI)
  sets/*.bln1, sets.json      (1.5.0, step 6) the ready-made sets (sets/, tools/make_sets.sh) to download, send or hear:
                              their list for the Sets page and the emulator's "Hear a set"; README.txt (sets/README.md)
  studio/                     (BLN Web Studio, phase 1) design a set in the browser: lanes, inspector, racks;
                              in development (Ugo, 2026-12-14): built, but in no navbar and not on the landing page
                              (web/bln_studio.html, web/studio_model.js and the Sets page's modules beside it)
  sounds/                     (BLN-1) the Sounds page: each preset's parts alone, each layer's voices (tools/make_sounds.py,
                              rendered in the host simulator; left out, with a warning, where there's no ffmpeg,
                              or BLN_NO_SOUNDS is set: tools/serve_site.sh skips it unless --sounds)
  manual/index.html, img/     the manual (tools/manual_html.py, from docs/MANUAL.md); search.json, its search's index
  guide/                      (BLN-1) every task with the FM-1's controls for it lit (tools/make_guide.py, docs/guide/guide.json)
  cheatsheets/                the printable cheat sheets (docs/cheatsheets: each page and its PDF), and their list;
                              (1.6.0's recipes, none since BLN-1: they started from DUB-1's recipes) a "Recipes" group
                              for sets.json's "sheets", where a set has them
  firmware/bln-VERSION.fwsc   the package the installer writes; also the download
  firmware/dev/bln-X.Y.Z.N.fwsc  (Ugo's, 2026-12-12) main's dev firmware, where there is one (2026-12-13: its 4th
                              number N, main's commits since release X.Y.Z)
  firmware/index.html         the downloads: the release (the default) and the dev build, told apart; channels.json the
                              same for tools

  tools/make_pages.py build/bln-0.0.4.fwsc 0.0.4 OUT_DIR

The dev firmware ("Publish the site" builds it from main): BLN_DEV_PKG its package (./build.sh --release X.Y.Z.N, identity
FM-1_8XXYYZZNNN), BLN_DEV_COMMIT its full commit, BLN_DEV_DATE its commit date
(ISO); BLN_REL_DATE the release's date. Left out: Dev is the release, said so.

The package must be a release build (./build.sh --release X.Y): its identity, FM-1_8XXYYZZ, is what
the installer checks the download against and what the FM-1 reports after the install."""
import html
import os
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "web"))
from make_site import product_of, strip_module  # noqa: E402  (Felucca's: the package format)

REPO = "https://github.com/ugobriasco/bln-1"

LANDING = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BLN-1 · Techno for the FM-1</title>
<meta name="description" content="A generative techno machine for the M-VAVE FM-1: a hard kick, 16th hats, a rolling bass and slow filter builds, playing itself, and played live.">
<meta name="theme-color" content="#111111">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Space+Grotesk:wght@500;700&amp;family=IBM+Plex+Mono:wght@400;500;600&amp;display=swap">
<link rel="stylesheet" href="bln1.css">
<style>
.hero { padding: 64px 0 48px; border-bottom: 1px solid var(--bln-rule); }
.kicker { display: flex; align-items: center; gap: 12px; font-size: 13px; text-transform: uppercase; letter-spacing: .16em; color: var(--bln-accent); }
.kicker::before { content: ""; width: 10px; height: 10px; background: var(--bln-accent); }
.hero h1 { font-size: clamp(88px, 16vw, 220px); line-height: .85; margin: 16px 0 24px; }
.hero-row { display: flex; flex-wrap: wrap; gap: 32px; align-items: flex-end; justify-content: space-between; }
.lede { font-size: 19px; line-height: 1.5; max-width: 40rem; margin: 0; flex: 1 1 28rem; }
.status { border: 1px solid var(--bln-rule); padding: 14px 18px; font-size: 13px; color: var(--bln-muted); max-width: 20rem; flex: 0 1 20rem; }
.status b { display: block; color: var(--bln-ink); text-transform: uppercase; letter-spacing: .14em; font-weight: 500; }
.ways { display: grid; grid-template-columns: repeat(auto-fit, minmax(240px, 1fr)); margin: 48px 0 0;
        border-left: 1px solid var(--bln-rule); border-top: 1px solid var(--bln-rule); }
.ways a { display: block; padding: 24px; min-height: 150px; background: var(--bln-panel); text-decoration: none; color: var(--bln-ink);
          border-right: 1px solid var(--bln-rule); border-bottom: 1px solid var(--bln-rule); }
.ways a:hover, .ways a:focus-visible { background: #202020; color: var(--bln-ink); }
.ways a.go { background: var(--bln-accent); color: var(--bln-ground); }
.ways a.go:hover, .ways a.go:focus-visible { background: #ff7440; color: var(--bln-ground); }
.ways a.go span, .ways a.go i { color: var(--bln-ground); }
.ways i { font-style: normal; font-size: 12px; letter-spacing: .16em; color: var(--bln-muted); }
.ways strong { display: block; font-family: var(--bln-display); font-weight: 700; font-size: 30px; text-transform: uppercase; margin: 6px 0; }
.ways span { font-size: 14px; color: var(--bln-muted); }
.ways code { font-size: 12px; }
.chain { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); border-top: 2px solid var(--bln-ink); }
.chain div { padding: 18px 18px 18px 0; }
.chain b { display: block; font-family: var(--bln-display); font-size: 22px; text-transform: uppercase; }
.chain p { margin: 0; color: var(--bln-muted); font-size: 14px; }
.shots { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 16px; }
.shots img { width: 100%; height: auto; image-rendering: pixelated; border: 1px solid var(--bln-rule); }
.fork { display: grid; grid-template-columns: 14px minmax(0, 1fr); gap: 24px; margin-top: 64px; }
.fork p { margin: 0; font-size: 14px; color: var(--bln-muted); max-width: 54rem; }
</style>
</head>
<body class="bln">
<div class="bln-hazard" aria-hidden="true"></div>
<header class="site"><a class="home" href="./">BLN-1</a><nav aria-label="BLN-1"><a href="emu/">Emulator</a><a href="install/">Install</a><a href="sets/">Sets</a><a href="sounds/">Sounds</a><a href="manual/">Manual</a><a href="guide/">Guide</a><a href="__REPO__">Source</a></nav></header>
<main class="bln-wide">
<section class="hero">
  <div class="kicker">Firmware for the M-VAVE FM-1 · v__VERSION__</div>
  <h1>BLN-1</h1>
  <div class="hero-row">
    <p class="lede">A generative techno machine that plays itself from the moment it is on. Hard kick, long rumble,
    16th hats, a rolling bass and slow filter builds, for a dark room and a long night.</p>
    <p class="status"><b>Status</b>Early releases, numbered from 0.0.1: twelve Berlin techno presets, the Drop and
    its descent, Berlin ping voices. The controls are DUB-1's, with BLN-1's additions.</p>
  </div>
</section>
<nav class="ways" aria-label="Get BLN-1">
  <a class="go" href="install/"><i>01</i><strong>Install</strong><span>Chrome or Edge, the FM-1 plugged in by USB. Nothing to install on the computer.</span></a>
  <a href="emu/"><i>02</i><strong>Try it</strong><span>The same code the FM-1 runs, in your browser, with sound. No FM-1 needed.</span></a>
  <a href="sets/"><i>03</i><strong>Sets</strong><span>Back up your pieces and sets, send a set to the FM-1, make your own.</span></a>
  <a href="sounds/"><i>04</i><strong>Sounds</strong><span>Each preset's instruments one at a time, and every voice to choose from.</span></a>
  <a href="manual/"><i>05</i><strong>Manual</strong><span>Getting started in a few minutes, then everything else. Ask it a question.</span></a>
  <a href="guide/"><i>06</i><strong>Guide</strong><span>What do you want to do? The buttons, knobs and keys for it, lit on the FM-1.</span></a>
  <a href="cheatsheets/"><i>07</i><strong>Cheat sheets</strong><span>One A4 page each, to print and keep by the FM-1.</span></a>
  <a href="firmware/"><i>08</i><strong>Download</strong><span>__PKG__, the release, for the command-line installer; and main's dev build, marked as such.</span></a>
  <a href="__REPO__"><i>09</i><strong>Source</strong><span>GitHub, GPL-3.0-only.</span></a>
</nav>
<h2>// Signal chain</h2>
<div class="chain">
  <div><b>Kick</b><p>Four on the floor, tuned to the key, ducking everything else.</p></div>
  <div><b>Hats</b><p>A shaker on the 16ths, an open hat off the beat, a rim, a rare clap.</p></div>
  <div><b>Bass</b><p>A sub on its grooves, from a drone to a roller; FM basses with bite.</p></div>
  <div><b>Stab</b><p>Off-beat chords through a resonant filter, into a tape echo that can feed back past 100%.</p></div>
</div>
<h2>// Screens</h2>
<div class="shots">
  <img src="img/screen-launch.png" width="240" height="240" alt="The launch screen: BLN-1, Techno Station, between hazard stripes">
  <img src="img/screen-main.png" width="240" height="240" alt="The main screen on Ufer: the spectrum under the chord Dm, the layers' meters, the lanes of the bar">
  <img src="img/screen-perform.png" width="240" height="240" alt="The Arrangement page: a desk's meters, a row a part and the master, the duck under it">
</div>
<section class="fork" aria-label="Fork notice">
  <div class="bln-hazard" aria-hidden="true"></div>
  <p>BLN-1 is a fork of <a href="https://github.com/sbegueria/fm1-dub">DUB-1</a> by sbegueria, itself a fork of
  <a href="https://github.com/charlesvestal/fm1-amb">AMB-1</a> by Charles Vestal, built on Felucca by Leo Kuroshita
  (Hügelton Instruments). It is not affiliated with or supported by their authors. Installing firmware is at your own
  risk; to go back, use the installer's "Back to the stock firmware" or M-VAVE's updater from
  <a href="https://www.m-vave.com/download">m-vave.com/download</a>. M-VAVE and FM-1 are trademarks of their owners.</p>
</section>
</main>
<div class="bln-hazard" aria-hidden="true"></div>
</body>
</html>
"""


# the cheat sheets, in the order they're read (docs/cheatsheets: NAME.html and NAME.pdf), each with its line
SHEETS = [
    ("panel", "The panel", "Every button, knob and key, and what holding one does."),
    ("screens", "Every screen", "The screen map: which button reaches each page, its knobs, the held screens, the keys."),
    ("arrangement", "Arrangement", "The desk: the meters, the parts' strips, the throws, the moves, the Drop, the sirens."),
    ("chords", "Chords", "The eight slots, Hold, Loop and Walk, the Prog walk, the Walk page, the Key page."),
    ("chord-voice", "Chord voice", "The stab's sound: its envelope, colour, FM and LFO."),
    ("pings", "Pings", "The pings' four loops, their nine voices, their FM."),
    ("bass", "Bass", "The bass's density, octave, groove and fifth, and its voice."),
    ("drums", "Drums", "The kick's shapes, the hits, the hats, the rumble; the pattern page."),
    ("noise", "Noise", "The noise machine: its density, air, tone and decay, its width and sends."),
    ("space", "The space", "The echo, the plate and the width."),
    ("effects", "Effects", "The sixteen effects and where each lives; REC held."),
    ("variety", "Variety", "How the music changes: Vary, Motion, Drift, Energy, the LFO pages."),
    ("songs", "Songs and sets", "Endless, Song and Set; the intro and outro; Transition."),
    ("pieces", "Presets", "The twelve Berlin presets, each after a record."),
    ("screen", "The screen", "Everything the screen shows, page by page."),
]

CHEATS = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BLN-1 · Cheat sheets</title>
<meta name="description" content="BLN-1's cheat sheets: one printable A4 page for each part of the machine.">
<meta name="theme-color" content="#111111">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Space+Grotesk:wght@500;700&amp;family=IBM+Plex+Mono:wght@400;500;600&amp;display=swap">
<link rel="stylesheet" href="../bln1.css">
__STYLE__
</head>
<body class="bln">
<div class="bln-hazard" aria-hidden="true"></div>
<header class="site"><a class="home" href="../">BLN-1</a><nav aria-label="BLN-1"><a href="../emu/">Emulator</a><a href="../install/">Install</a><a href="../sets/">Sets</a><a href="../sounds/">Sounds</a><a href="../manual/">Manual</a><a href="../guide/">Guide</a><a href="__REPO__">Source</a></nav></header>
<main class="bln-wide">
<h1 class="sheets">Cheat sheets</h1>
<p class="lede">One A4 page each, for BLN-1 __VERSION__. Open a sheet to read it on screen, or take its PDF to print.</p>
<nav class="ways" aria-label="The cheat sheets">
__LIST__
</nav>
__RECIPES__<p class="small">The manual has the details: <a href="../manual/">the manual</a>, and <a href="../guide/">the guide</a> the controls for each task.</p>
</main>
</body>
</html>
"""


def cheatsheets(version, out):
    """the sheets (each page with its sheet.css, and its PDF) and their list"""
    src = SRC / "docs" / "cheatsheets"
    shutil.copytree(src, out, ignore=shutil.ignore_patterns(".*"))
    rows = []
    for name, title, line in SHEETS:
        for ext in ("html", "pdf"):
            if not (src / f"{name}.{ext}").exists():
                raise SystemExit(f"no docs/cheatsheets/{name}.{ext}: run tools/make_cheatsheets.sh")
        rows.append(f'  <a href="{name}.html"><strong>{html.escape(title)}</strong><span>{html.escape(line)}'
                    f'</span></a><a class="pdf" href="{name}.pdf" aria-label="{html.escape(title)}, PDF">PDF</a>')
    # (1.6.0's recipes) the recipe sheets, as sets/sets.json lists them (tools/make_sets.sh: each set's "sheets", in its
    # pieces' order; tools/make_recipe_sheets.py and make_cheatsheets.sh made them)
    recipes = []
    for o in json.loads((SRC / "sets" / "sets.json").read_text(encoding="utf-8")):
        for i, (piece, sheet) in enumerate(zip(o["pieces"], o.get("sheets") or [])):
            if not sheet:
                continue
            page = sheet[:-len(".pdf")] + ".html"
            for p in (page, sheet):
                if not (SRC / "docs" / p).exists():
                    raise SystemExit(f"no docs/{p}: run tools/make_recipe_sheets.py and tools/make_cheatsheets.sh recipes")
            rel = sheet[len("cheatsheets/"):]
            line = f"{o['name']}, piece {i + 1}: how to make it by hand, as its recipe video shows."
            recipes.append(f'  <a href="{html.escape(rel[:-4])}.html"><strong>{html.escape(piece)}</strong><span>'
                           f'{html.escape(line)}</span></a><a class="pdf" href="{html.escape(rel)}" '
                           f'aria-label="{html.escape(piece)}, recipe, PDF">PDF</a>')
    rec = ""
    if recipes:
        rec = ('<h2>Recipes</h2>\n<p class="small">One A4 page for each piece of the Uptown and B-Channel sets: the '
               'moves from DUB-1\'s own pieces, the rhythms and every value. The sets are on the '
               '<a href="../sets/">Sets page</a>.</p>\n<nav class="ways" aria-label="The recipe sheets">\n' +
               "\n".join(recipes) + "\n</nav>\n")
    style = ("<style>\n.ways { display: grid; grid-template-columns: minmax(0, 1fr) auto; border-left: 1px solid var(--bln-rule); "
             "border-top: 1px solid var(--bln-rule); margin: 0 0 32px; }\n.ways a { display: block; padding: 16px 20px; text-decoration: none; "
             "color: var(--bln-ink); background: var(--bln-panel); border-right: 1px solid var(--bln-rule); border-bottom: 1px solid var(--bln-rule); }\n"
             ".ways a:hover, .ways a:focus-visible { background: #202020; }\n.ways a.pdf { display: flex; align-items: center; color: var(--bln-accent); }\n"
             ".ways strong { display: block; font-family: var(--bln-display); font-size: 20px; text-transform: uppercase; }\n"
             ".ways span { color: var(--bln-muted); font-size: 14px; }\nh1.sheets { font-size: clamp(48px, 8vw, 96px); margin: 48px 0 16px; }\n"
             ".lede { max-width: 44rem; }\n</style>")
    (out / "index.html").write_text(CHEATS.replace("__STYLE__", style).replace("__VERSION__", html.escape(version))
                                    .replace("__LIST__", "\n".join(rows)).replace("__REPO__", REPO).replace("__RECIPES__", rec), encoding="utf-8")


def ready_sets(out):
    """(1.5.0, step 6) the ready-made sets beside the Sets page: each file sets/sets.json lists, read first (the Python
    twin: a SET, its CRC, its name and pieces as listed), with the list and the README"""
    sys.path.insert(0, str(SRC / "tools"))
    import bln1_container as D
    listed = json.loads((SRC / "sets" / "sets.json").read_text(encoding="utf-8"))
    for o in listed:
        c = D.parse((SRC / "sets" / o["file"]).read_bytes())
        meta = next(ch for ch in c["chunks"] if ch["id"] == b"META")
        if c["header"]["kind"] != 2 or D.name(meta["name"]) != o["name"]:
            raise SystemExit(f"sets/{o['file']}: not the set sets/sets.json lists (tools/make_sets.sh)")
        shutil.copy(SRC / "sets" / o["file"], out / o["file"])
    shutil.copy(SRC / "sets" / "sets.json", out / "sets.json")
    shutil.copy(SRC / "sets" / "README.md", out / "README.txt")


EMU_SWITCH = """<nav class="emu-switch" aria-label="Emulator version" style="display:flex;flex-wrap:wrap;gap:.5rem;\
align-items:center;margin:.6rem 1rem;font:600 .9rem 'IBM Plex Mono',ui-monospace,monospace">
<span>Emulator:</span>__REL__<span aria-hidden="true">|</span>__DEV____NOTE__</nav>
"""


def emu_switch(page, version, dev_label, is_dev, what="Emulator",
               note="(main, not released: what's being made; install only the release)"):
    """(Ugo's, 2026-12-11) the switch between the release's emulator (emu/) and main's (emu/dev/) at the top of each;
    the dev copy's links to the site one folder further up. (2026-12-12) The installer's too (install/, install/dev/)"""
    t = page.read_text(encoding="utf-8")
    if is_dev:                                   # (its ../ links: the site's, from emu/dev/)
        t = re.sub(r'(["\'(`])\.\./', r'\1../../', t)
    dev_name = f"Dev · {dev_label}" if dev_label else f"Dev · same as {version}"
    on = ' aria-current="page" style="color:#ff5a1f"'

    def link(href, text, cur):
        return f'<a href="{href}"{on}>{html.escape(text)}</a>' if cur else f'<a href="{href}">{html.escape(text)}</a>'
    nav = EMU_SWITCH.replace("Emulator version", f"{what} version").replace("<span>Emulator:</span>", f"<span>{what}:</span>") \
        .replace("__REL__", link("../" if is_dev else "./", f"Release {version}", not is_dev)) \
        .replace("__DEV__", link("./" if is_dev else "dev/", dev_name, is_dev)) \
        .replace("__NOTE__", f"<span>{html.escape(note)}</span>" if is_dev and dev_label else "")
    m = re.search(r"</header>\s*", t) or re.search(r"<body[^>]*>\s*", t)
    if not m:
        raise SystemExit(f"{page}: no </header> or <body> to put the switch after")
    page.write_text(t[:m.end()] + nav + t[m.end():], encoding="utf-8")


DOWNLOADS = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BLN-1 · Download</title>
<meta name="description" content="BLN-1's firmware packages: the release, and main's dev build.">
<meta name="theme-color" content="#111111">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Space+Grotesk:wght@500;700&amp;family=IBM+Plex+Mono:wght@400;500;600&amp;display=swap">
<link rel="stylesheet" href="../bln1.css">
<style>
h1.dl { font-size: clamp(48px, 8vw, 96px); margin: 48px 0 16px; }
.builds { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); border-left: 1px solid var(--bln-rule);
          border-top: 1px solid var(--bln-rule); margin: 0 0 32px; }
.build { padding: 24px; background: var(--bln-panel); border-right: 1px solid var(--bln-rule); border-bottom: 1px solid var(--bln-rule); }
.build.rel { border-top: 6px solid var(--bln-accent); }
.build.dev { border-top: 6px solid transparent; border-image: repeating-linear-gradient(-45deg, var(--bln-accent) 0 8px, var(--bln-ground) 8px 16px) 6 0 0 0; }
.build i { font-style: normal; font-size: 12px; letter-spacing: .16em; text-transform: uppercase; color: var(--bln-muted); }
.build strong { display: block; font-family: var(--bln-display); font-weight: 700; font-size: 34px; text-transform: uppercase; margin: 6px 0 12px; }
.build dl { display: grid; grid-template-columns: auto minmax(0, 1fr); gap: 4px 16px; font-size: 14px; margin: 0 0 16px; }
.build dt { color: var(--bln-muted); }
.build dd { margin: 0; overflow-wrap: anywhere; }
.build p { font-size: 14px; color: var(--bln-muted); }
.build a.btn { display: inline-block; margin: 4px 8px 4px 0; padding: 8px 14px; text-decoration: none; border: 1px solid var(--bln-ink); color: var(--bln-ink); }
.build.rel a.btn.go { background: var(--bln-accent); border-color: var(--bln-accent); color: var(--bln-ground); }
.lede { max-width: 44rem; }
</style>
</head>
<body class="bln">
<div class="bln-hazard" aria-hidden="true"></div>
<header class="site"><a class="home" href="../">BLN-1</a><nav aria-label="BLN-1"><a href="../emu/">Emulator</a><a href="../install/">Install</a><a href="../sets/">Sets</a><a href="../sounds/">Sounds</a><a href="../manual/">Manual</a><a href="../guide/">Guide</a><a href="__REPO__">Source</a></nav></header>
<main class="bln-wide">
<h1 class="dl">Download</h1>
<p class="lede">Two builds of the firmware. The <b>release</b> is the one to use: tagged, tested and kept. The
<b>dev</b> build is main as it is now, made on every change: to try what is coming, at your own risk. The FM-1 shows
which one it runs on its start screen, after "BLN-1": three numbers are a release (<code>0.0.9</code>), a fourth
makes it a dev build (<code>0.0.9.12</code>: the 12th change after 0.0.9).</p>
<div class="builds">
__BUILDS__
</div>
<p class="small">Install from Chrome or Edge with the <a href="../install/">web installer</a> (its Release | Dev
switch at the top), or with the command-line installer from the source:
<code>python3 tools/fm1_install.py FILE.fwsc</code>. Older releases are kept on
<a href="__REPO__/releases">GitHub Releases</a>, and so are dev builds from a feature branch (tagged
<code>vX.Y.Z.N</code>), marked Pre-release.</p>
</main>
<div class="bln-hazard" aria-hidden="true"></div>
</body>
</html>
"""


def downloads(out, rel, dev):
    """(Ugo's, 2026-12-12) firmware/index.html: the release and the dev build side by side, told apart; channels.json"""
    def row(k, v):
        return f"<dt>{html.escape(k)}</dt><dd>{v}</dd>"

    def block(b, cls, title, note, install):
        rows = [row("Version", f"<code>{html.escape(b['version_shown'])}</code>"), row("File", html.escape(b["file"].split("/")[-1])),
                row("Size", f"{b['size'] // 1024} KB"), row("SHA-256", f"<code>{b['sha256']}</code>")]
        if b.get("commit"):
            rows.insert(1, row("Commit", f'<a href="{REPO}/commit/{b["commit"]}"><code>{b["commit"][:7]}</code></a>'))
        if b.get("date"):
            rows.insert(1, row("Date", html.escape(b["date"][:10])))
        return (f'<section class="build {cls}"><i>{html.escape(cls == "rel" and "Stable" or "Unstable")}</i>'
                f'<strong>{html.escape(title)}</strong><dl>{"".join(rows)}</dl><p>{note}</p>'
                f'<a class="btn go" href="{html.escape(b["file"])}" download>Download .fwsc</a>'
                f'<a class="btn" href="{install}">Install in the browser</a></section>')
    tag = f'{REPO}/releases/tag/v{rel["version"]}'
    builds = [block(rel, "rel", f"Release {rel['version']}",
                    f'The tagged release, the one the installer writes by default. Its notes and older releases: '
                    f'<a href="{tag}">GitHub Release v{html.escape(rel["version"])}</a>.', "../install/")]
    if dev:
        builds.append(block(dev, "dev", "Dev · main",
                            f"Built from main after {html.escape(rel['version'])}, not released: work in progress, "
                            "possibly unstable. Back up your pieces and sets first; installing the release over it "
                            "takes you back.", "../install/dev/"))
    else:
        builds.append(f'<section class="build dev"><i>Unstable</i><strong>Dev · main</strong><p>No dev build '
                      f'right now: main is the release, {html.escape(rel["version"])}, or its last change did not '
                      f'build. The release is the one to use.</p></section>')
    (out / "index.html").write_text(DOWNLOADS.replace("__BUILDS__", "\n".join(builds)).replace("__REPO__", REPO),
                                    encoding="utf-8")
    pub = lambda b: b and {k: b[k] for k in ("version", "version_shown", "file", "size", "sha256", "commit", "date") if b.get(k)}
    (out / "channels.json").write_text(json.dumps({"release": pub(rel), "dev": pub(dev)}, indent=1) + "\n", encoding="utf-8")


def installer(product, pkg_rel, version, channel, commit=""):
    """the installer page: web/amb_installer.html with fm1pkg.js, fm1ota.js and the package's metadata inlined"""
    page = (SRC / "web" / "amb_installer.html").read_text(encoding="utf-8")
    lib = strip_module((SRC / "web" / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((SRC / "web" / "fm1ota.js").read_text(encoding="utf-8"))
    meta = json.dumps({"version": version, "product": product, "pkg": "../firmware/" + pkg_rel,
                       "sets": "../sets/bln1sets.js", "channel": channel, "commit": commit[:7]})
    for mark in ("/*LIB*/", "/*META*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"amb_installer.html must contain {mark} once")
    return page.replace("/*LIB*/", lib).replace("/*META*/", meta)


def build_info(pkg, raw, file, version, shown, **more):
    import hashlib
    return dict(version=version, version_shown=shown, file=file, size=len(raw), sha256=hashlib.sha256(raw).hexdigest(),
                **{k: v for k, v in more.items() if v})


def main(pkg, version, out):
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_8\d{6}", product):
        raise SystemExit(f"{pkg}: identity {product!r}: make a release build (./build.sh --release X.Y)")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = f"bln-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    if out.exists():
        shutil.rmtree(out)
    for d in ("install/dev", "sets", "manual", "firmware"):
        (out / d).mkdir(parents=True)
    shutil.copy(pkg, out / "firmware" / name)
    rel = build_info(pkg, raw, name, version, version.upper(), date=os.environ.get("BLN_REL_DATE", ""))
    # (Ugo's, 2026-12-12) main's dev firmware, where "Publish the site" built one; (2026-12-13) version X.Y.Z.N, identity
    # FM-1_8XXYYZZNNN
    devfw = None
    dev_pkg = os.environ.get("BLN_DEV_PKG", "")
    if dev_pkg and Path(dev_pkg).is_file():
        draw = Path(dev_pkg).read_bytes()
        dver = os.environ.get("BLN_DEV_VERSION") or Path(dev_pkg).stem[len("bln-"):]
        if not re.fullmatch(r"\d{1,2}\.\d{1,2}\.\d{1,2}\.\d{1,3}", dver):
            raise SystemExit(f"{dev_pkg}: dev version {dver!r}: make it ./build.sh --release X.Y.Z.N")
        if not re.fullmatch(r"FM-1_8\d{9}", product_of(draw)) or b"FELUCCA-LOADER-1" not in draw:
            raise SystemExit(f"{dev_pkg}: not a dev build's package (identity FM-1_8XXYYZZNNN) with its update loader")
        dname = f"bln-{dver}.fwsc"
        (out / "firmware" / "dev").mkdir()
        shutil.copy(dev_pkg, out / "firmware" / "dev" / dname)
        devfw = build_info(dev_pkg, draw, "dev/" + dname, dver, dver, commit=os.environ.get("BLN_DEV_COMMIT", ""),
                         date=os.environ.get("BLN_DEV_DATE", ""))
        devfw["product"] = product_of(draw)
    elif dev_pkg:
        print(f"site: no {dev_pkg}: no dev firmware (Dev is the release)", file=sys.stderr)
    downloads(out / "firmware", rel, devfw)
    # the installer: the release's (install/), the dev build's (install/dev/; none: the release's again), a switch on both
    # (Decisions 5: the check asks a 1.5+ FM-1 its full version)
    (out / "install" / "index.html").write_text(installer(product, name, version, "release"), encoding="utf-8")
    (out / "install" / "dev" / "index.html").write_text(
        installer(devfw["product"], devfw["file"], devfw["version_shown"], "dev", devfw.get("commit", "")) if devfw else
        installer(product, name, version, "release"), encoding="utf-8")
    dlabel = f"main {devfw.get('commit', '')[:7] or devfw['version'].split('.')[-1]}" if devfw else ""
    inote = "(not released: work in progress; for everyday use, install the release)"
    emu_switch(out / "install" / "index.html", version, dlabel, False, "Firmware", inote)
    emu_switch(out / "install" / "dev" / "index.html", version, dlabel, True, "Firmware", inote)
    # (1.5.0) the Sets page, its modules beside it (the emulator has its own copies: web/emu/build.sh); (step 7b) the cue
    # editor's two
    shutil.copy(SRC / "web" / "bln1_sets.html", out / "sets" / "index.html")
    for f in ("bln1sets.js", "bln1container.js", "bln1cues.js", "bln1cuetables.js", "bln1makeset.js"):
        shutil.copy(SRC / "web" / f, out / "sets" / f)
    ready_sets(out / "sets")
    # (BLN Web Studio, phase 1) the Studio: its page and modules (the ready-made sets read from ../sets/, the emulator from
    # ../emu/dev/, main's, else ../emu/)
    (out / "studio").mkdir(parents=True, exist_ok=True)
    shutil.copy(SRC / "web" / "bln_studio.html", out / "studio" / "index.html")
    for f in ("studio_model.js", "bln1sets.js", "bln1container.js", "bln1cuetables.js", "bln1makeset.js"):
        shutil.copy(SRC / "web" / f, out / "studio" / f)
    # the manual (a complete page; its images beside it)
    subprocess.run([sys.executable, str(SRC / "tools" / "manual_html.py"), str(SRC / "docs" / "MANUAL.md"),
                    str(out / "manual" / "index.html")], check=True, capture_output=True)
    shutil.copytree(SRC / "docs" / "img", out / "manual" / "img")
    # the landing page and its screenshots
    shutil.copytree(SRC / "docs" / "img", out / "img")
    shutil.copy(SRC / "web" / "bln1.css", out / "bln1.css")   # (BLN-1) the industrial look, every page's
    (out / "index.html").write_text(LANDING.replace("__VERSION__", html.escape(version)).replace("__PKG__", name)
                                    .replace("__REPO__", REPO), encoding="utf-8")
    emu = SRC / "build" / "emu"
    if not (emu / "amb.wasm").exists():
        raise SystemExit("no build/emu/amb.wasm: run web/emu/build.sh (needs Emscripten)")
    shutil.copytree(emu, out / "emu")
    dev = SRC / "build" / "emu-dev"
    dev_label = os.environ.get("BLN_EMU_DEV", "")
    if not (dev / "amb.wasm").exists():         # (a release: dev is the release until main moves on)
        dev, dev_label = emu, ""
    shutil.copytree(dev, out / "emu" / "dev")
    emu_switch(out / "emu" / "index.html", version, dev_label, False)
    emu_switch(out / "emu" / "dev" / "index.html", version, dev_label, True)
    # the screen reader's words files (fm1-reader): every one ever made, for the devices that point at them
    shutil.copytree(SRC / "web" / "words", out / "words")
    cheatsheets(version, out / "cheatsheets")
    # (BLN-1) the guide, its panel pictures, and the manual's search (docs/guide/guide.json)
    subprocess.run([sys.executable, str(SRC / "tools" / "make_guide.py"), str(out)], check=True)
    # (BLN-1) the Sounds page, rendered from this source
    if os.environ.get("BLN_NO_SOUNDS"):
        print("site: BLN_NO_SOUNDS set: no Sounds page", file=sys.stderr)
    elif shutil.which("ffmpeg"):
        subprocess.run([sys.executable, str(SRC / "tools" / "make_sounds.py"), str(out / "sounds")], check=True)
    else:
        print("site: no ffmpeg: no Sounds page", file=sys.stderr)
    (out / ".nojekyll").write_text("")
    print(f"site: {out}: index.html, install/ ({product}), install/dev/ ({devfw['version'] if devfw else 'the release'}), sets/, studio/, manual/, guide/, cheatsheets/, sounds/, emu/, words/, firmware/{name} ({len(raw)} B)")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
