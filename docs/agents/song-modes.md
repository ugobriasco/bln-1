# Each song its own Mode, and the Set page's rows (format 49)

Ugo, 2026-12-22: the Set page (GLO; GLO again until the song-pick change, see song-pick.md) shows the set's name and one row a song (number, name, chord, BPM, mode), and
Endless / Song / Set is each song's own. Endless plays until its outro is called (HOME held + PLAY), then goes on
to the next song as a Set one does; before, it rested.

## Storage

- `slot_t.par[P_SMODE]` always existed; `global_par()` (project.c) made it the player's. It no longer does, so this
  costs no project RAM. `player_par()` = the global ones plus `P_SMODE`: left out of recipe prints, `untouched_now`,
  and cue checks, so a piece with only its Mode changed still counts as untouched.
- `mode48()`: files before format 49 have junk in the slots' `P_SMODE`; every slot takes the one global value.
- `wfmt()`: a set or a save is written as 49 only when a slot's Mode differs from the global one.
- A recipe reset (GLO held 3 s) keeps the Mode.
- Site and tool twins, byte for byte the same output: `web/bln1makeset.js`, `tools/bln1_set.py`; also
  `web/studio_model.js`, `web/bln1cues.js` (`modeOf`).

## Engine (amb.c)

- `tr_on()`: goes on for every Mode but Song (1). In Endless only a called outro gets there.
- `P_SMODE` sent during a hand-over (`en_tr_cue`) is the next piece's: held in `tr_smode`, taken by `tr_smode_take()`
  in `tr_reset()` / `tr_restart()`, so the old song still ends by its own.
- `song_start()`: an Endless piece entered by Mix or Segue plays its intro, then `song_bar()` lets the song go
  (`EN_SG_OFF`). `song_bo_on` = 0 then: no outro planned. Turned to Song or Set in that intro, its end is planned.

## Page (ui.c, `SL_*`)

- Rows from `SL_Y0`, `SL_ROW` 15 px; the name is cut at the chord's column by a background rect.
- The chord is written as HOME writes it (`sl_chord()`): the first written chord, else the scale's home chord.
- A carried tempo shows as "128→142". Transition is live in every Mode.

## Tests

Browser build: `tests/host/emu_set_test.mjs` (needs emcc). Host: `modes D` or `modes DDDDDDDD` sets the pieces' Modes, `expect modeN V` checks one; probes `setlit`, `setnext`,
`setdim`, `setcut`. Scenarios: `blnmodes.amb`, `setpage.amb`, `transition.amb`, `blnsongtop.amb`.
