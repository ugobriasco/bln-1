# Chords: Hold / Loop / Walk and the Prog walk (UX plan phase 4)

Ugo (2026-12-12): "the chord patterns often go in a dissonant path; ideally the walk should stay in prog techno",
"hold/walk is a nice control".

## P_PMODE (param 88)
- bits 0-1: walk character `EN_WALK_HOME/WANDER/FREE/PROG` (PROG = 3, new).
- bit 2 `EN_PLOOP`: Loop (the slots in turn). bit 3 `EN_PHOLD` (new): Hold, the chord-change block's `due`/`early`
  conditions are skipped; EDIT held (`en_next_chord`) still moves on.
- Range 0..15. The Chords page KNOB 4 (K_PLAY): 0 Hold (= LOOP|HOLD), 1 Loop, 2 Walk (no bits). Picking Walk while
  Change (P_DRIFT) is on Hold sets Change to 8 bars, otherwise Walk would never move.
- K_WALK and ALGORITHM keep the LOOP|HOLD bits.
- `en_piece` sets every Berlin recipe (not -DEN_DUB1_RECIPES builds) to `EN_PLOOP | EN_PHOLD | EN_WALK_PROG` = 15.
  bln_prints unchanged (P_PMODE is set after the recipe, as before with Loop).

## Prog walk (amb.c)
- `PROG_OFS {0,8,10,5,3,7}` = i, bVI, bVII, iv, bIII, v (semitones from the key root); `PROG_W` weights.
  `prog_away` counts chords away from home; the 4th is always home.
- `prog_kind(i)`: the triad's third checked against `EN_MODE_POOL[par[P_MODE]]`, the other third if not in mode.
- `slot_walk_set` writes an explicit chord when Prog (kind, root, type Triad); add9 (minor, 20%) or sus2 (on home,
  15%) only if the 2nd is in the mode. No sevenths.
- `walk_fill`: in Prog the gaps after slot 1 are filled with walk moves at once.
- DUB-1 save formats: project.c own_of returns 47 if Hold or Prog is used (format 47 already from phase 2).

## Tests / tools
- tests/scenarios/blnprog.amb (BLN build): starts at par88 15, chord root stays 2 (D, Ufer) for 60 s, KNOB 4 cycle.
- chords.amb: Play Walk/Loop/Hold texts and values.
- Host `chordlog` prints the chord's notes as they change (used for the preview renders).
- Previews: /mnt/project-files/bln1-audio/prog-walk/ (Play on Walk, Change 4 bars).
