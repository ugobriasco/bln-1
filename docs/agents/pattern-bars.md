# Multi-bar drum patterns (format 47)

UX plan phase 2 (Ugo, 2026-12-12: "the drum machine does not target all sections of the pattern").

## Data
- `P_DPATB0 .. P_DPATB0 + 14` (amb.h, after `P_SHAPE`): bars 2-4 hits, 5 lanes each. Bar 1 stays `P_DPAT0..4`.
  `EN_DPAT_W(d, b)` gives lane d's word in bar b. Accents (`P_DACC0..4`) and per-step bits (`P_DSTEP0`) are shared by all bars.
- `P_DMODE` (Play) is now 0..3 = Auto, 1 bar, 2 bars, 4 bars (`EN_DBARS(m)`). Old saves' 1 ("Pattern") = 1 bar.
- `P_NPARAMS` is 254. Commands carry the param index in 8 bits (amb.c `q[]`): 255 is the ceiling.
- Command queue `QN` raised 512 -> 528 (assert: twice a piece's params). `project_t` 5,196 -> 5,468 B (assert in
  project.c); the scratch union grows with it (+272 B RAM). Check the release size summary.

## Engine (amb.c)
- `en_dbar` = `bar & (bars - 1)`, set in `bar_start()` and when Play or a bar word changes (`dbar_set`).
  2 bars play 1-2-1-2, 4 bars 1-2-3-4 twice per 8-bar phrase (bar 4 on the phrase's B bars).
- `dpat(d)` reads `EN_DPAT_W(d, en_dbar)`. Sequencer code is EN_COLD; `dpat` itself is not (tiny change).

## UI (ui.c)
- `ui.pbar` = bar shown/edited; `pat_bar()` clamps it to Play's bars; `pat_w(d)` the word edited.
- On V_PAT / V_STEP, OCT-/OCT+ page bars (`pat_oct`), both = copy bar into the next (`oct_mute` path).
  With Auto or 1 bar: card "1 BAR / turn Play to 2 or 4 bars". The drums' level is no longer on OCT there.
- `pat_grow()` (from `knob_set(P_DMODE)`): an all-empty new bar is filled from bar `b % old_bars`.
- Header "BAR n/N  OCT: BARS"; playhead only when `en_dbar == pat_bar()`.
- `bl_drum()` includes the bar words (preset blend swaps them on the downbeat).

## Saves and tools
- `PROJ_FORMAT 47`, `NPAR46 = P_DPATB0`, `U46`/`U47` in project.c. Release `own_of()` returns 47 always; DUB-1 test
  builds write 46 unless Play >= 2 or a bar word is set.
- Set tools: `LIFT[46] = 239` in web/bln1makeset.js and tools/bln1_set.py `_lift`.
- Regenerate `web/bln1cuetables.js` (`python3 tools/gen_cue_tables.py`).

## Tests
- tests/scenarios/patternbars.amb (host keys `dbar`, `kicklane`, `dbarseen`); levels.amb: OCT on Pattern no longer
  changes the level; format 46 -> 47 in the scenarios that expect it.
