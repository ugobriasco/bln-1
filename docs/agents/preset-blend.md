# Preset blend (BLN-1): technical notes for agents

Since 2026-12-22 PRESETS changes the piece only on the Set page or with GLO or HOME held: see `song-pick.md`. "PRESETS
turned" below means one of those.

Human-facing description: `docs/MANUAL.md`, "Changing piece while playing (BLN-1)". This file holds the
implementation details.

## What it is

PRESETS turned while playing no longer calls `set_piece()` at once (that applied every parameter mid-bar,
jumped the tempo and the echo time, and reseeded). It cues the piece and hands it over layer by layer from the
next phrase downbeat over 8 bars. All of it is app-side control logic in `firmware/src/app/ui.c` (XIP flash,
not `.fast_text`): no engine change, no save-format change. RAM: about 20 B in the `ui` struct.

## Code (ui.c)

- `preset_turn(e, cut)`: the PRESETS handler. At rest, during a Set's own hand-over (`en_tr_cue`), or with
  HOME held (`cut`), it calls `set_piece()` at once (finishing a blend in progress first). Else it cues
  (`bl_cue`), re-cues, calls off (turned back to `proj.piece` before the downbeat: `bl_off`), or queues
  `bl_nx` during the mix.
- `blend_tick()`, from `ui_frame()` after `set_tick()`: the stages, timed on `en_bars` (sixteenths since play).
  `ui.bl_h` = hand-over downbeat, the next multiple of 128 sixteenths at least 32 away.
  - `BL_CUED`: `en_tempo_glide(new tempo)` at cue time (2 BPM/s). Ramps from max(cue, h-4 bars) to h+4
    bars: `P_CCUT` to -30 (quadratic), `P_CLOW` and `P_PLOW` to -30; pings level out over h+2..h+4,
    chord level over h+3..h+4, `P_CECHO` to 100 over h+2..h+4.
  - At `en_bars + 1 >= h` (one sixteenth early, so the engine queue has applied them by the downbeat): every
    `bl_drum()` parameter from `proj.slot[to].par` (kit, kick, hats, drum patterns/steps, noise, swing, duck),
    except `P_CRACKLE`, which ramps in over h..h+4. Stage `BL_DRUMS`.
  - At h+3.5 bars: `en_freeze(1)` unless the user already holds the echo (`ui.bl_frz`).
  - At `en_bars + 1 >= h + 4 bars`: `project_piece(to)` (so `keep()` stores the old piece and its loops), then
    every non-drum parameter except `P_TEMPO` (the glide has it), `P_ETIME` while held, and the four ramped
    ones; `P_CHORD`/`P_PINGS` 0 and `P_CLOW`/`P_PLOW` +50; `en_pool`, `en_pings`, `en_seed`, `en_regrow`,
    `ui.prog_from`. Stage `BL_IN`.
  - h+6: `en_freeze(0)`, `P_ETIME` sent. Chord level in over h+6..h+7, pings h+7..h+8; `P_CLOW` +50 to the
    piece's over h+6..h+8, `P_PLOW` over h+7..h+8.
  - h+8: the ramped values sent as `proj.par` has them; done; `bl_nx` cued if set.
  - Stopped mid-blend: before the downbeat called off; after it, the new piece applied whole.
- Ramped values are sent only when their integer value changes (`bl_send`, `ui.bl_sent`).
- Header: during `BL_CUED`/`BL_DRUMS` the piece tag shows the cued piece in `K_ACC` (orange).

## Song and Set: from the new song's top

Ugo, 2026-12-22: PRESETS in Song/Set used to keep the old song's place (bar 96 of one was bar 96 of the next).
Now, with the new piece's `P_SMODE` nonzero (its own since format 49, docs/agents/song-modes.md):
- `BL_CUED` -> `BL_DRUMS`, a sixteenth before the downbeat: `en_song_top(1)` first, then `P_SINTRO..P_SKIND`
  (otherwise sent at bar 4), then the drums. The HOME cut: `set_piece()` then `en_song_top(0)`.
- Engine: `C_TRANS` with a = 0xFE sets `st_ask`; the next `tick()` with st == 0 runs `song_top()` (amb.c): `sixteenth`,
  `bar`, `en_bars` to 0 and `song_start()`, as `tr_restart()`, but the faders carry on from where they are, the Drop's and
  a movement's bar marks (`cl_b*`, `ds_b0`, `mv_b*`) move with the count, no notes off, no loop reset. The kick and any
  part the intro opens with stay up (`song_ent` -4); `song_mx` keeps Shape's intro high-pass off the kick. `st_on` = 4 bars: chord, pings and bass held at `song_cap` (their
  faders at the change) for the blend. `st_ask` also stops a Set's `en_tr_cue` being raised meanwhile.
- `en_bars` restarts under the blend: `bl_now()` = `en_bars + ui.bl_o`, `bl_o` set to `bl_h` once the restart is seen.
- Cued in an outro: the downbeat is no later than `en_song_be`. If the Set's own cue comes first, `set_tick` takes the
  piece cued by hand instead of the next one.
- Endless ignores all of it. Test: `tests/scenarios/blnsongtop.amb`.

## Tests and renders

- `tests/scenarios/blnblend.amb` (`# (build: BLN)`): cue, glide, piece change at bar 20, call-off, HOME cut.
- Older scenarios and host scripts that turned PRESETS while playing and expected an instant change now wrap
  the turn in `press HOME` / `release HOME` (the cut). New scripts that just want a piece should do the same,
  or use the host's `piece N`, which calls `set_piece()` directly. `tools/make_recipe_sheets.py` too.
- Renders: a host script with `wav` + `tlog`; the hand-over is where `tlog` column 5 (bars) reaches 16 when
  cued in bars 10-13.

## Tempo on OCT- / OCT+ (Arrangement page)

`oct_tempo(d)` in ui.c: on `V_PERF` (where `oct_layer()` is -1) `oct_step` sends `knob_set(P_TEMPO, ±1)` (the Key
page's path: `en_tempo_glide`, 2 BPM/s while playing) and shows the big ring; `oct_mute` (both together) sets the
recipe's tempo (`en_piece`). Test: `tests/scenarios/blnocttempo.amb`.

## Never slower (tempo carry)

Ugo, 2026-12-11: a piece changed while playing never slows the music. `ui.tlive` holds the tempo playing when it is
a carried one (0: the piece's own); `proj.par[P_TEMPO]` (the saved value) is never changed by it.
- `tempo_carry(to)` = max(the tempo now, or `carry_from` during a HOME-held spin, and the piece's own). Used by
  `bl_cue` (the glide), the blend's bar-4 stage, `set_piece` while playing (then `en_set(P_TEMPO, tlive)`), and
  `set_tick`'s `en_trans` tempo for Segue/Mix (so the engine's Mix glide only goes up).
- Cleared: the Key page's Tempo / OCT tempo (`knob_set(P_TEMPO)`), GLO reset, set loads, and when the music stops
  (`blend_tick`, the engine set back to the piece's own). Visuals that read `proj.par[P_TEMPO]` (ripple timing,
  reader text) show the piece's own value meanwhile.
- HOME-held spin: `ui.cut_base` is the tempo before the first click; clicks under 1 s apart carry from it, so
  passing through a faster piece doesn't ratchet.
- Host: `expect endiff` skips `P_TEMPO` while `ui.tlive`. Tests: `blntempokeep.amb`; `blnmix.amb` now glides up
  (Night Drive 120 to Pressure 126); `transition.amb`'s Pressure to Haze Mix keeps 126.
