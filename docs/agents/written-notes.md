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
