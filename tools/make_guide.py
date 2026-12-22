#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""BLN-1's guide and the manual's search, from docs/guide/guide.json (the tasks), docs/MANUAL.md and the cheat sheets:

  guide/index.html        every task by what it's for, each with its picture and its steps
  guide/img/<task>.svg    the FM-1 panel with the task's controls lit and numbered in order
  manual/search.json      the search's index: the tasks, every block of the manual (its id), the sheets' text
  bln1-search.js          the search (web/bln1-search.js), for the manual and the guide

  tools/make_guide.py OUT_DIR       (make_pages.py runs it; OUT_DIR is the site)

It fails when a task names a control, a manual section or a cheat sheet that isn't there, so a change that moves a page
breaks the build, not the guide. Format and rules: docs/agents/manual-search-and-guide.md."""
import html
import json
import re
import shutil
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "tools"))
import manual_html  # noqa: E402
from make_pages import SHEETS  # noqa: E402

GUIDE = SRC / "docs" / "guide" / "guide.json"

# The panel, as tools/gen_manual_figures.py draws it for the manual (the same places, in BLN-1's colours)
W, H = 1000, 720
INK, MUTED, ACC, GROUND, BODY, TRAY = "#e8e6e1", "#8a857c", "#ff5a1f", "#111111", "#2a2928", "#1c1b1a"
WHITE_NOTES = "F G A B C D E F G A B C D E F G".split()
BLACK_AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14]
BLACK_NOTES = "F# G# A# C# D# F# G# A# C# D# F#".split()


def controls():
    """every control: name -> (kind, x, y, w, h); knobs by their centre, the rest by their box"""
    c = {"MASTER": ("knob", 105, 92, 24, 0), "SELECT": ("knob", 215, 92, 24, 0),
         "PRESETS": ("knob", 105, 210, 24, 0), "ALGORITHM": ("knob", 215, 210, 24, 0),
         "OCT-": ("button", 72, 294, 82, 38), "OCT+": ("button", 170, 294, 82, 38)}
    for i in range(4):
        c[f"KNOB {i + 1}"] = ("knob", 610 + i * 104, 92, 22, 0)
    for i, (top, bot) in enumerate(zip(["FX", "SEL", "ENV", "LFO", "EDIT", "GLO"],
                                       ["HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"])):
        c[top] = ("button", 582 + i * 63, 158, 54, 48)
        c[bot] = ("button", 582 + i * 63, 264, 54, 48)
    x0, y0, bw, bh = 36, 400, W - 72, 270
    pitch = (bw - 24) / 16
    kw = pitch * 0.78
    for i in range(16):
        c[f"white {i + 1}"] = ("white", x0 + 12 + i * pitch + (pitch - kw) / 2, y0 + bh * 0.43, kw, bh * 0.52)
    for k, a in enumerate(BLACK_AFTER):
        c[f"black {k + 1}"] = ("black", x0 + 12 + (a + 1) * pitch - kw / 2, y0 + bh * 0.06, kw, bh * 0.33)
    return c


CONTROLS = controls()
FONT = "'IBM Plex Mono', ui-monospace, Menlo, monospace"


def step_tag(step, kind):
    """what to do with it, under its number: press, press ×3, hold, turn, tap"""
    do = step.get("do") or {"knob": "turn", "button": "press"}.get(kind, "tap")
    return do + (f" ×{step['times']}" if step.get("times", 1) > 1 else "")


def panel_svg(task):
    """the panel with the task's controls lit (orange) and numbered, the step's action beside each number"""
    lit = {}
    for n, st in enumerate(task["steps"], 1):
        for name in ([st["on"]] if isinstance(st["on"], str) else st["on"]):
            lit.setdefault(name, (n, step_tag(st, CONTROLS[name][0])))
    t = lambda x, y, s, size=14, fill=MUTED, weight=600, anchor="middle": (  # noqa: E731
        f'<text x="{x:.1f}" y="{y:.1f}" text-anchor="{anchor}" font-family="{FONT}" font-size="{size}" '
        f'font-weight="{weight}" fill="{fill}">{html.escape(s)}</text>')
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" role="img" '
         f'aria-label="{html.escape(alt_text(task))}">',
         f'<rect width="{W}" height="{H}" fill="{BODY}"/>',
         f'<rect x="300" y="44" width="236" height="236" fill="#0b0b0b"/>',
         t(418, 170, "BLN-1", 34, "#3a3936", 700),
         f'<rect x="58" y="284" width="210" height="58" fill="{TRAY}"/>',
         f'<rect x="568" y="146" width="400" height="236" fill="{TRAY}"/>',
         f'<rect x="36" y="400" width="{W - 72}" height="270" fill="{TRAY}"/>']
    badges = []
    for name, (kind, x, y, w, h) in CONTROLS.items():
        on = name in lit
        stroke, sw = (ACC, 6) if on else ("#4a4845", 2)
        if kind == "knob":
            s.append(f'<circle cx="{x}" cy="{y}" r="{w}" fill="#161615" stroke="{stroke}" stroke-width="{sw}"/>'
                     f'<line x1="{x}" y1="{y - w + 4}" x2="{x}" y2="{y - w + 13}" stroke="{INK}" stroke-width="3"/>')
            s.append(t(x, y - w - 12, name, 18 if on else 15, ACC if on else MUTED, 700 if on else 600))
            # the number left of the knob, what to do under it
            if on:
                badges.append((None, None, x, y - w - 50))
        elif kind == "button":
            s.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{ACC if on else "#1f1e1d"}" '
                     f'stroke="{stroke}" stroke-width="{2 if on else sw}"/>')
            s.append(t(x + w / 2, y + h / 2 + 6, name, 16 if on else 14, GROUND if on else INK, 700 if on else 600))
            # the number on its corner; what to do above the top row, under the bottom row (the trays' free space)
            ty = y + h + 24 if name.startswith("OCT") or y > 200 else y - 24
            if on:
                badges.append((None, None, x + w / 2, ty))
        elif kind == "white":
            s.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{ACC if on else "#d8d5ce"}"/>')
            i = int(name.split()[1])
            s.append(t(x + w / 2, y + h - 12, WHITE_NOTES[i - 1], 14, GROUND if on else "#6b675f"))
            if on:
                badges.append((x + w / 2, y + 40, x + w / 2, 400 + 270 + 34))
        else:
            s.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{ACC if on else "#5e5a53"}"/>')
            if on:
                badges.append((x + w / 2, y + 30, x + w / 2, 394))
        if on:
            badges[-1] = badges[-1] + (*lit[name], kind, name)
    for bx, by, tx, ty, n, tag, kind, name in badges:
        if bx is not None:                       # a key: its number on it
            s.append(f'<rect x="{bx - 19:.1f}" y="{by - 19:.1f}" width="38" height="38" fill="{GROUND}"/>')
            s.append(t(bx, by + 10, str(n), 28, ACC, 700))
            tag = ("W" if kind == "white" else "B") + name.split()[1] + " " + tag
            tw = 11.5 * len(tag) + 14
            s.append(f'<rect x="{tx - tw / 2:.1f}" y="{ty - 19:.1f}" width="{tw:.1f}" height="26" fill="{GROUND}"/>')
            s.append(t(tx, ty, tag, 19, ACC, 700))
            continue
        # a knob or a button: the step's number and what to do, one label beside it (centred on it)
        tw = 11.5 * len(tag) + 14
        x0 = tx - (36 + tw) / 2
        s.append(f'<rect x="{x0:.1f}" y="{ty - 18:.1f}" width="36" height="36" fill="{ACC}"/>')
        s.append(t(x0 + 18, ty + 9, str(n), 26, GROUND, 700))
        s.append(f'<rect x="{x0 + 36:.1f}" y="{ty - 18:.1f}" width="{tw:.1f}" height="36" fill="{GROUND}" stroke="{ACC}" stroke-width="2"/>')
        s.append(t(x0 + 36 + tw / 2, ty + 7, tag, 19, ACC, 700))
    s.append("</svg>")
    return "".join(s)


def alt_text(task):
    return f"The FM-1 for “{task['title']}”: " + "; ".join(f"{n}. {st['say']}" for n, st in enumerate(task["steps"], 1))


def sheet_text(name):
    """a sheet's words, without its styles, scripts and drawings"""
    t = (SRC / "docs" / "cheatsheets" / f"{name}.html").read_text(encoding="utf-8")
    t = re.sub(r"(?is)<(style|script|svg|head)\b.*?</\1>", " ", t)
    t = re.sub(r"(?i)</(p|li|tr|h\d|div|td|th)>", ". ", t)
    t = html.unescape(re.sub(r"<[^>]+>", " ", t))
    t = re.sub(r"\s*\.(\s*\.)+", ".", re.sub(r"\s+", " ", t))
    return t.strip(" .")


GUIDE_PAGE = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BLN-1 · Guide</title>
<meta name="description" content="BLN-1's guide: what you want to do on the FM-1, and the buttons, knobs and keys that do it, lit on a drawing of the panel.">
<meta name="theme-color" content="#111111">
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Space+Grotesk:wght@500;700&amp;family=IBM+Plex+Mono:wght@400;500;600&amp;display=swap">
<style>
h1.g { font-size: clamp(56px, 10vw, 120px); margin: 40px 0 12px; }
.lede { max-width: 44rem; font-size: 17px; }
.jump { display: flex; flex-wrap: wrap; gap: 6px; margin: 24px 0 8px; }
.jump a { padding: 8px 12px; border: 1px solid var(--bln-rule); text-decoration: none; font-size: 13px; }
.jump a:hover { border-color: var(--bln-ink); }
section.cat > h2 { font-size: 14px; letter-spacing: .2em; color: var(--bln-accent); margin: 56px 0 16px; }
.cards { display: grid; grid-template-columns: repeat(auto-fill, minmax(min(100%, 330px), 1fr)); gap: 1px;
         background: var(--bln-rule); border: 1px solid var(--bln-rule); }
.card { background: var(--bln-panel); padding: 16px; display: flex; flex-direction: column; gap: 10px; }
.card:target { outline: 2px solid var(--bln-accent); outline-offset: -2px; }
.card img { width: 100%; height: auto; display: block; }
.card h3 { font-size: 20px; text-transform: none; margin: 0; line-height: 1.15; }
.card ol { margin: 0; padding: 0; list-style: none; counter-reset: s; font-size: 14px; }
.card li { counter-increment: s; display: grid; grid-template-columns: 26px 1fr; gap: 8px; padding: 5px 0; border-top: 1px solid var(--bln-rule); }
.card li::before { content: counter(s); background: var(--bln-accent); color: var(--bln-ground); font-weight: 600; width: 22px; height: 22px;
                   display: grid; place-items: center; font-size: 13px; }
.card .more { margin-top: auto; font-size: 13px; color: var(--bln-muted); }
</style>
<link rel="stylesheet" href="../bln1.css">
<script src="../bln1-search.js" defer></script>
</head>
<body class="bln">
<div class="bln-hazard" aria-hidden="true"></div>
<header class="site"><a class="home" href="../">BLN-1</a><nav aria-label="BLN-1"><a href="../emu/">Emulator</a><a href="../install/">Install</a><a href="../sets/">Sets</a><a href="../sounds/">Sounds</a><a href="../studio/">Web Studio</a><a href="../manual/">Manual</a><a href="../guide/" aria-current="page">Guide</a><a href="__REPO__">Source</a></nav></header>
<main class="bln-wide">
<h1 class="g">Guide</h1>
<p class="lede">What do you want to do? Find it below, or ask. Each task shows the FM-1 with the controls to use lit in
orange and numbered in order: press, hold, turn or tap, then the manual's section and the cheat sheet that go with it.</p>
<form class="ask" role="search" action="./" data-index="../manual/search.json">
<label for="ask-q">Ask the manual</label>
<div class="row"><input id="ask-q" name="q" type="search" placeholder="How do I change the BPM?" autocomplete="off" enterkeyhint="search"><button>Ask</button></div>
</form>
<div id="ask-out" aria-live="polite"></div>
<nav class="jump" aria-label="The guide's parts">__JUMP__</nav>
__CATS__
<p class="small" style="margin-top:48px">A page's button pressed again goes on to its next page (HOME: Form, Song, Key, Drop). The
<a href="../manual/">manual</a> has the details, the <a href="../cheatsheets/">cheat sheets</a> a page for each part to print.</p>
</main>
<div class="bln-hazard" aria-hidden="true"></div>
</body>
</html>
"""


def check(g, heads):
    """every task's controls, section and sheet exist; ids unique"""
    sheets = {n for n, _, _ in SHEETS}
    seen, bad = set(), []
    for t in g["tasks"]:
        where = f"task {t.get('id')!r}"
        for k in ("id", "cat", "title", "words", "steps", "manual", "sheet"):
            if k not in t:
                bad.append(f"{where}: no {k}")
        if t["id"] in seen or not re.fullmatch(r"[a-z0-9-]+", t["id"]):
            bad.append(f"{where}: id repeated or not a-z0-9-")
        seen.add(t["id"])
        if t["cat"] not in g["categories"]:
            bad.append(f"{where}: category {t['cat']!r} not in categories")
        if t["manual"] not in heads:
            bad.append(f"{where}: no manual section #{t['manual']} (a heading's id, as manual_html.py makes it)")
        if t["sheet"] not in sheets:
            bad.append(f"{where}: no cheat sheet {t['sheet']!r}")
        for st in t["steps"]:
            for name in ([st["on"]] if isinstance(st["on"], str) else st["on"]):
                if name not in CONTROLS:
                    bad.append(f"{where}: no control {name!r}")
            if not st.get("say"):
                bad.append(f"{where}: a step says nothing")
    for hid, names in g["chapters"].items():
        if hid not in heads:
            bad.append(f"chapters: no manual section #{hid}")
        bad += [f"chapters: {hid}: no cheat sheet {n!r}" for n in names if n not in sheets]
    if bad:
        raise SystemExit("docs/guide/guide.json:\n  " + "\n  ".join(bad))


def main(out):
    out = Path(out)
    g = json.loads(GUIDE.read_text(encoding="utf-8"))
    manual_html.convert((SRC / "docs" / "MANUAL.md").read_text(encoding="utf-8"))
    blocks = list(manual_html.BLOCKS)
    heads = {}
    for ln in (SRC / "docs" / "MANUAL.md").read_text(encoding="utf-8").splitlines():
        m = re.match(r"(#{2,4}) (.+)", ln)
        if m:
            title = m.group(2).strip()
            heads[manual_html.slug(title)] = re.sub(r"^\d+\. ", "", title)
    check(g, heads)
    titles = {n: t for n, t, _ in SHEETS}
    (out / "guide" / "img").mkdir(parents=True, exist_ok=True)
    tasks = []
    for t in g["tasks"]:
        (out / "guide" / "img" / f"{t['id']}.svg").write_text(panel_svg(t), encoding="utf-8")
        tasks.append({"id": t["id"], "cat": t["cat"], "title": t["title"], "words": t["words"],
                      "steps": [st["say"] for st in t["steps"]], "img": f"guide/img/{t['id']}.svg", "alt": alt_text(t),
                      "manual": [f"manual/#{t['manual']}", heads[t["manual"]]],
                      "sheet": [f"cheatsheets/{t['sheet']}.html", titles[t["sheet"]]]})
    index = {"syn": g["synonyms"], "tasks": tasks, "manual": [list(b) for b in blocks],
             "sheets": [[n, t, sheet_text(n)] for n, t, _ in SHEETS]}
    (out / "manual").mkdir(parents=True, exist_ok=True)
    (out / "manual" / "search.json").write_text(json.dumps(index, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
    shutil.copy(SRC / "web" / "bln1-search.js", out / "bln1-search.js")
    # the guide page
    cid = lambda c: re.sub(r"[^a-z0-9]+", "-", c.lower()).strip("-")  # noqa: E731
    cats = []
    for c in g["categories"]:
        cards = []
        for t in g["tasks"]:
            if t["cat"] != c:
                continue
            steps = "".join(f"<li>{html.escape(st['say'])}</li>" for st in t["steps"])
            cards.append(f'<article class="card" id="{t["id"]}"><img src="img/{t["id"]}.svg" alt="{html.escape(alt_text(t))}" '
                         f'width="1000" height="720" loading="lazy"><h3>{html.escape(t["title"])}</h3><ol>{steps}</ol>'
                         f'<p class="more"><a href="../manual/#{t["manual"]}">Manual: {html.escape(heads[t["manual"]])}</a> · '
                         f'<a href="../cheatsheets/{t["sheet"]}.html">Sheet: {html.escape(titles[t["sheet"]])}</a></p></article>')
        cats.append(f'<section class="cat" id="{cid(c)}" aria-label="{html.escape(c)}"><h2>{html.escape(c)}</h2>'
                    f'<div class="cards">{"".join(cards)}</div></section>')
    jump = "".join(f'<a href="#{cid(c)}">{html.escape(c)}</a>' for c in g["categories"])
    page = GUIDE_PAGE.replace("__JUMP__", jump).replace("__CATS__", "\n".join(cats)) \
        .replace("__REPO__", "https://github.com/ugobriasco/bln-1")
    (out / "guide" / "index.html").write_text(page, encoding="utf-8")
    print(f"guide: {len(tasks)} tasks, {len(blocks)} manual blocks, {len(SHEETS)} sheets -> {out}/guide, {out}/manual/search.json")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
