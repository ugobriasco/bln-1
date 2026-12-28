# Written notes for Chord, Pings, Bass (format 48)

Ugo, 2026-12-15: in the Studio, written notes are the seed and BLN-1 grows it. He chose that notes **follow the chord walk**.

## Data
- `P_NOTE0 = 254` (amb.h, after the pattern's bars). `P_NPARAMS` is now 278. Tracks `EN_NT_CHORD/PINGS/BASS` (0, 1, 2),
  8 int16 words each: `EN_NOTE_W(t, st)`. Step 2k is word k's low byte and 2k+1 its high byte. Names "Chord notes 1..8",
  "Pings notes 1..8", "Bass notes 1..8".
- Step byte: 0 = rest, 0x7F = tie (`EN_NOTE_TIE`, holds the note before), bit 7 = accent (`EN_NOTE_ACC`).
  Pings and Bass use 1..0x7E = 64 + semitones over the root of **the chord playing** (`chord_pcs[0]`), so a riff
  moves with the walk. For Chord, any 1..0x7E strikes the chord playing.
- A track with any word set plays only its notes. Its generated notes (stabs, ping loops, the bass groove) are left
  out. All 0 means as before: every recipe, and every format 47 or older read back.
- The command queue now carries the param index in 11 bits (`c << 27`, 5 bits of command). Before, it was 8 bits
  with a ceiling of 255. `QN` is 576.

## Engine (amb.c, all EN_COLD sequencer)
- `note_on(t)`, `note_step(t, st)`. Bass: `bass_written(st)` -> `bass_sound()` (split out of `bass_hit`), with a gate
  that runs to the next step that isn't a tie (a tie also lengthens a sounding gate). Chord: in `tick()`, written
  strikes replace `en_stab_pat` and call `stab_fire()`. Pings: the loops don't ring while written; each sixteenth
  `bell_voice(0, ping_written(semi), ...)` (loop 0's register, Ping oct).
- MIDI out: chord channel 1, pings 2, bass 3, as before.

## BLN Studio's Clips: longer notes, and what's played (Ugo, 2026-12-27)
Browser build only (`EN_WEB`): the FM-1's image is unchanged, and a set still holds one bar.
- `web_notes(song, track, bars)` (amb_web.c; the worklet's `notes`): pings or bass of 2 or 4 bars for one of the 8 songs, in the
  same step bytes. `note_step()` reads them by the song's bar (`sixteenth >> 4`) while their first bar is the one in `par`: a
  song not theirs, or changed since, plays its own bar. Ties go on over the bar's line (`NOTE_ON`).
- `web_played()` (the worklet's `listen` on, then `played` on its frames): each note the engine sends to MIDI, also with MIDI
  out off, plus the Play synth's (0x9E, 0x8E) and the chord, as it changes and at each strike (0xB0: root, notes). When, in 1/16 of a sixteenth since
  PLAY; pings and bass with their semitones from the chord's root + 64 (`web_ev`, `web_part`).
- Ping oct's preview ping is left out when the value is the same: the Studio puts its set in again after every edit.
- Known, as on the FM-1: a held bass note sounds longer than written. `bass_written` counts the ties when it strikes (k - 0.1
  steps), then each tie adds a step again: 4 steps written sound 6.9. Not changed here, as it changes how sets sound.
- Test: `tests/host/emu_clips_test.mjs`.

## Evolution of the written bar (Ugo, 2026-12-16)
- Ugo: "the seed has the rhythm; evolution takes over". He chose to reuse each part's Vary (no new params, RAM 292 B left).
- `note_evolve(t, st, &oct)`: amount = `lay_a[VY_*]` x 4 (Form's Vary plus the part's Vary, as generated parts use
  it), capped at 1. At 0 (Vary 0 or the part's Hold) the bar plays exactly as written. Draws come from `ph.seed`
  (step, phrase bar), so a returning phrase plan repeats. A note is left out (not step 1, not the phrase's first bar)
  with a x 0.3. Bass and Pings go an octave up with a x 0.2. In the phrase's last bar, rests on steps 13-16 are filled
  with a x 0.7 (the last note before, unaccented; Chord: a strike).
- Studio: the Evolution sidebar's Chord, Pings and Bass knobs say so in their tooltip when that track is written.

## Saves and tools
- `PROJ_FORMAT 48`, `NPAR47 = P_NOTE0`, `U47`/`U48` in project.c. The release always writes 48. DUB-1 builds write 47
  unless a note word is set. `project_t` went from 5,468 to 5,900 B, and the scratch grows by 432 B with it.
  RAM: about +1.1 KB in all (project, scratch, the engine's par, the queue). Check the release log's .data+.bss line.
- `LIFT[47] = 254` in web/bln1makeset.js and tools/bln1_set.py. `web/bln1cuetables.js` regenerated.
- ui.c `bl_drum()`: the note words don't count as drums (they blend with the rest).
- The Studio (web/studio_model.js): `written`, `noteStep`, `setNoteStep`, `clearNotes`, `NOTE_*`. `losses(set, 47)`
  lists the written tracks.

## Tests
- tests/scenarios/blnnotes.amb (BLN build): host `setpar N V` and `expect lastnoteC` / `notesseenC` (pitch classes
  over the chord's root, bit 0 = root) / `notecountC`.
- tests/host/studio_test.mjs: round trip, firmware word layout, format 47 losses.

## Manual
- Studio-only for now: no device controls. Add it to the manual when the Studio goes public (Ugo decides).
