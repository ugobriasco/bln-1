# Choosing the song: PRESETS and GLO

- Ugo, 2026-12-22: the GLO pages swapped (Set first); the song picked on the Set page or with GLO held. PRESETS alone was
  Energy for a day (PR 81).
- Ugo, 2026-12-23, for playing with a mixer: PRESETS alone is the song again, with the blend; the GLO way is a cut 3 s after
  the last click; the screen says which song is coming. Energy is on the Form page's KNOB 1 alone again.

## What each does (`firmware/src/app/ui.c`)

- `PG_SEQ`: GLO's pages are `V_SMODE`, then `V_SETUP`. `button()` opens `V_SMODE` from any other page. `V_SETUP` is still
  the page below `NPAGES`, and `page_of(V_SMODE)` is still `V_SETUP` (the lit button only).
- PRESETS (`EN_PRESET`), in this order:
  1. HOME held: `preset_turn(e, 1)`, a cut on each click.
  2. GLO held, or `V_SMODE`: `piece_pick(e)`. At rest it changes at once. Playing, `ui.pk_to` / `ui.pk_t` hold the pick, and
     `pick_tick()` cuts to it `PICK_MS` (3000) after the last click, or at once if the music stops. A cued blend is called
     off by the first click; one already mixing is finished at the cut. Turned back to the piece playing: nothing.
  3. The Play pages: the synth's Level.
  4. Elsewhere: `preset_turn(e, 0)`, the blend (`preset-blend.md`). It drops a pick that is waiting.
- The held GLO or HOME is marked used; with GLO, `ui.reset_done = 1` stops the KEEP HOLDING card and the 3 s reset.
- The cut is `piece_now()`, as HOME's: the sound changes at once, not on the bar; a Song or Set piece starts its intro on the
  next bar; the tempo never drops (`tempo_carry`).
- ALGORITHM on `V_SMODE`: `oct_tempo()` with `accel()`: the lit song's `P_TEMPO`.
- Header: `hdr_move()` says what is on its way (a pick, a blend, or a Set's own Segue or Mix over its last eight bars), `draw_move()` draws it in
  place of the section and the phrase's cells. `ui.bl_from` is the piece a blend leaves. Too wide: the piece it leaves is
  dropped first, then the count.
- Set page: `set_cued()` is the piece picked and not in yet; `set_mark()` is where the arrow is: that one, else `set_next()`.
- No engine change, no save format change.

## Tests and scripts

- `tests/scenarios/blnsongpick.amb`. On the Set page a script's `turn PRESET` is the 3 s cut while playing: leave the page
  first (`tap HOME`) for the blend.
- One `tap GLO` is the Set page, two are Setup.
