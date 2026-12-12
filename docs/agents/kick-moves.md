# Kick moves: Pickup, Roll, Shape (agent notes)

Human-facing: `docs/MANUAL.md` (the Drums page's Pickup, the Hats page's Roll, the Arrangement page's Shape), the
drums and arrangement cheat sheets, the guide's tasks `kick-pickup`, `drum-roll`, `kick-shape-ride`.

Ugo (2026-12-11) asked for ghost hits and double kicks at phrase ends, a rolling low tom under the kick, and
structural automation (the kick high-passed in transitions, the rumble's decay riding the sections). Plan doc:
https://claude.ai/artifact/D9iyQw2jBYzoiLTBwW8efc. Steady kick first: `steady-kick.md`.

- Parameters (format 46): `P_KPICK` (0..3, `EN_KPICK_NAME`), `P_ROLL` (0..3, `EN_ROLL_NAME`), `P_SHAPE` (0..100),
  after `P_DESC`. `NPAR45 = P_KPICK`. The release writes 46 always (`own_of` in project.c), because an older save's
  piece takes the new parameters from its recipe (`newpar`), so a piece with all three Off saved as 45 would come
  back on. DUB-1 test builds write 46 only when one is on.
- Recipes: `KMOVE` in `en_piece` (release build only), not in the `PIECES` rows, so `bln_prints.h` is unchanged.
- Engine (all `EN_COLD`, sequencer only, no fast code): `kmove_step` (from `tick`, after the kick's hit) fires the
  pickups (kick voice, `pk_duck` lowers a ghost's duck) and the roll (rim voice, `hit_kit[3] = 1` Deep, `hit_pm[3]`
  tuned to `kick_note + 24`); `kmove_tick` (each sixteenth) sets `lcut[5]` over the strip's own `lcut_k` and calls
  `rumble_set(am, tm)` on downbeats. `KDROP_OUT()`: with Shape up the Drop's build keeps the kick (swept by the
  filter); the player's own PERFORM Drop still cuts it.
- Phrase bars: `bar & 7` in the engine; MIDI-side `en_bars >> 4` is one bar behind (see the test).
- UI: Drums KNOB 4, Hats KNOB 4, Arrangement KNOB 2 (VIEW_KNOB, names, KNOB_HELP); MIDI CC 33-35.
- Test: `tests/host/kick_moves_test.c` (run_tests.sh `kick-moves`), ~60 s.
- Set tools: LIFT for 46 in `tools/dub1_set.py` and `web/dub1makeset.js`; `web/dub1cuetables.js` regenerated
  (`tools/gen_cue_tables.py`). The ready-made sets stay format 45: loading fills the moves from the recipes.
- Rumble drive (plan's PR C, the only fast-code change): `rb_dr` in `rumble_block`, per sixteenth of the rumble's
  rate, `y*(1+d)/(1+RB_DK*d*|y|)` (RB_DK 1.5), skipped at 0 so Shape 0 is bit-exact. `kmove_tick` sets it on
  downbeats: `s*{0,0,0,0,1,1,2,4}[pb]`, 0 in a Break, `4*s*cl_p` in the Drop's build. +91 B on x86 -Os for
  `rumble_block`; check the next release's fast-code line (588 B left on 0.0.8). Audible mostly at high Rumble
  (y is ~0.15 rms, ~0.85 peak whatever the knob).
