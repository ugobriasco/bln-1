# Choosing the song: GLO and PRESETS

Ugo, 2026-12-22: PRESETS alone was too easy to turn by accident and changed the song. His choice: the GLO pages swapped,
the song picked on the Set page or with GLO held, and PRESETS free for something else (Energy).

## What each does (`firmware/src/app/ui.c`)

- `PG_SEQ`: GLO's pages are `V_SMODE`, then `V_SETUP`. `button()` opens `V_SMODE` from any other page. `V_SETUP` is still
  the page below `NPAGES`, and `page_of(V_SMODE)` is still `V_SETUP` (the lit button only).
- PRESETS (`EN_PRESET`), in this order:
  1. GLO or HOME held, or `ui.view == V_SMODE`: `preset_turn(e, cut)`, `cut` with HOME held. The held button is marked
     used, so its release does nothing; with GLO, `ui.reset_done = 1` stops the KEEP HOLDING card and the 3 s reset.
  2. The Play pages: the synth's Level.
  3. Elsewhere: `turn(EN_PRESET, K_ENERGY, e)`, with Energy's notch at 0. Not saved, as the Form page's KNOB 1.
- ALGORITHM on `V_SMODE`: `oct_tempo()` with `accel()`: the lit song's `P_TEMPO`, from the tempo heard if one is carried.
- `set_cued()` is the piece picked by hand and not in yet; `set_mark()` is where the list's arrow is: that one, else
  `set_next()`. A picked row's name is drawn in the accent.
- No engine change, no save format change, no new RAM.

## Tests and scripts

- `tests/scenarios/blnsongpick.amb`.
- Scripts that pick a piece wrap the turn: `press GLO`, `turn PRESET n`, `release GLO`. HOME held still cuts. One
  `tap GLO` is the Set page, two are Setup.
