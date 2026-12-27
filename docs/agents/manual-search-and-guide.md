# Manual search and the guide (agent notes)

Ugo's ask (2026-12-11): the cheat sheets inside the manual, a search bar in the manual that answers questions such as
"how do I change BPM?", and a generated picture guide to the controls. Mock approved first.

## Files

- `docs/guide/guide.json`: the one source.
  - `tasks[]`: `id` (a-z0-9-, the guide's anchor), `cat` (one of `categories`), `title`, `words` (what people type,
    for the search), `steps[]` and `manual` / `sheet`.
    - Each step has `on`, `say`, and optionally `do` and `times`.
      - `on`: a control name, or a list of them.
      - `say`: the sentence shown.
      - `do`: press, hold, turn or tap. The default is turn for a knob, press for a button, tap for a key.
      - `times`: N, drawn as "press ×N".
    - `manual` is a heading id as `manual_html.slug()` makes it: `s3` for "3. Controls", `home-a-third-time-key` and so on.
    - `sheet` is a name from `make_pages.SHEETS`.
  - `synonyms`: a typed word maps to the words it also means (bpm → tempo). Stemmed both sides.
  - `chapters`: a heading id maps to the cheat sheets shown as cards under that heading in the manual.
- Control names: `MASTER SELECT PRESETS ALGORITHM`, `KNOB 1`–`KNOB 4`, `OCT-`, `OCT+`, the twelve buttons
  (`FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC`), `white 1`–`white 16` and `black 1`–`black 11` (counted from
  the lowest, as the manual does).
- `tools/make_guide.py OUT` (make_pages runs it after the cheat sheets) writes:
  - `guide/index.html`
  - `guide/img/<id>.svg`: the panel drawn with the same geometry as `gen_manual_figures.py`, the controls lit and
    numbered.
  - `manual/search.json`
  - `bln1-search.js`
  - It **fails the build** on an unknown control, heading, sheet or category, or a repeated id.
- `tools/manual_html.py` gives every paragraph, list item, table row and callout an id `bN` and fills `BLOCKS` (the
  search's manual entries). It also adds the Ask form and the sheet cards.
  - The ids are positional: they change when the manual changes. That's fine, because the index is rebuilt with the page.
- `web/bln1-search.js` is a client-side search with no server and no libraries:
  - It tokenises and stems words and expands synonyms. A synonym weighs at most 0.6 of the typed word.
  - Weights are by idf. Task fields: title ×3, words ×2, steps ×0.6.
  - It shows the top task as an answer card (picture + steps) when its score is ≥ 1.2 × the query's total weight.
  - Then up to 3 more tasks, 6 manual blocks (at most 2 per heading) and 3 sheets.
  - `?q=` asks on load.
  - Its CSS is in `web/bln1.css`.
- `docs/cheatsheets/thumbs/<name>.jpg` are the cards' pictures, written by `tools/make_cheatsheets.sh` (30 dpi
  `pdftoppm`). Reprint a sheet and its thumb follows.

## When the firmware changes

- A control moves, or a page gets a new knob: update the task's steps and run `python3 tools/make_guide.py /tmp/g`
  to validate.
- A new feature people will look for: add a task (and synonyms for its everyday words).
- Check answers in a browser: build the site (see site-and-emulator.md), serve `build/` and type real questions.
  Queries that were checked on 2026-12-11 include: "how do I change BPM?", "make it louder", "where is the drop?",
  "save my sound", "mute the kick", "make the bass louder", "change the kick sound", "make the hats busier",
  "sync to my DAW".

## Refreshing the pictures (0.1.1)

The manual's screens (`docs/img/screen-*.png`) and the cheat sheets' inlined screens are host renders; nothing
regenerates them on its own, so they drift as the firmware changes (by 0.1.1 the sheets still showed the removed
ripples, scope and tape, and DUB-1's Winter Set). After UI changes:

- `sh host/build_host.sh`, then with `build/host/amb_host_bln` (the Berlin recipes):
  - `tests/listen/shots.amb build/shots`: most of the manual's, the Play pages' last.
  - `tests/listen/shots_glide.amb build/shots`: the Walk page and the four glide shots (it needs Pages on All).
  - `tests/listen/sheet_shots.amb build/sheetshots`: the sheets' own (Pages on All, so the pages read `1/4` etc.).
- Copy `build/shots/screen-*.png` to `docs/img/`, then `python3 tools/sheet_shots.py` splices the sheets'
  pictures in by position (its MAP: a sheet whose picture count changed fails). Then reprint:
  `CHROME=/usr/bin/google-chrome sh tools/make_cheatsheets.sh` (cloud sessions: google-chrome is installed;
  the fonts load from fonts.googleapis.com).
- `docs/img/screen-launch.png` shows the version: build a one-off host with `'-DEN_VERSION="X.Y.Z"'` (the
  `amb_host_bln` line of `host/build_host.sh` plus that define) and shoot `splash 25` (the settled frame).
- Check the manual's alt texts against the new pictures (piece names, values, colours): they are hand-written.
- `screen-arrangement-song.png`: `build/host/amb_host_bln tests/listen/shots_ahead.amb docs/img`.
