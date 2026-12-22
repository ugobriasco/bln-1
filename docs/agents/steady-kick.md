# Steady kick (BLN-1): technical notes for agents

Human-facing description: `docs/MANUAL.md`, "The kick, a few phrases at a time" and Motion's zones.

Ugo (2026-12-11): "the drums vary a lot, we don't have the classic unz unz". With the Drums page's Kick on
**Four**, the kick is four on the floor in every bar.

- `KICK_STEADY()` in `firmware/src/dsp/amb.c`: `par[P_KDENS] >= 90` (the knob on Four; since the songs-and-sets
  pass Energy no longer lets it go: before, `pe(P_KDENS) >= 76` did, past about Energy -40). Always 0 under
  `-DEN_DUB1_RECIPES`, so the DUB-1 test builds (amb_test, reggae_test, the scenarios) behave as before.
- Where it acts: `kick_draw` (a Thin phrase keeps four; its `frand()` draw is still taken so the other random
  streams don't shift), `bar_start` (Motion's kick drop-out `kd_left` cleared, its `mo_u()` draws still taken),
  `fill_cut` (16: a fill leaves the kick alone), `ph_bar` (sparse/busy B bars keep the kick).
- Songs and sets (Ugo, 2026-12-11, on 0.0.8: "constant four-on-the-floor, not an intermittent pattern"): before,
  `song_kick` thinned the intro (One, then Half; a Mix's Half) and the outro (Half, then One), about 19% of a song's
  bars, and the outro's fader (`SONG_OUT[3]`, a hand-over's `fd_tgt[3]`) took the kick out for the last bars. Now
  on Four `song_kick` returns -1 (the piece's own shape: Four) and `song_tick` holds `fd_tgt[3] = song_cap[3]` to the
  outro's last bar, so a Set's hand-over has no kick gap. `song_kick` is `EN_COLD` now (no fast-code cost).
- The hats with it (Ugo, 2026-12-12, on 0.0.9: "why is the drumline pausing from time to time"). The kick was steady;
  what dropped out was the hats' part: Motion's "out and back" move (`mixer_tick`, `ow[4]`) took the hats right out
  for 4-20 bars about once a minute at Motion 40+, a song's intro had them in last (`SONG_IN` 0.72/0.78: no hats for
  ~26 of 32 bars) and its outro out first (`SONG_OUT[4]` from 0.0), so a Set's Mix hand-over ran ~45-50 bars of kick
  alone (~1.5 min, measured on Hauptraum with `tlog`). On Four now: `ow[4] = 0` (the move picks another part; its
  `mo_u()` draw count unchanged), the hats in at `SONG_HATS_IN` 0.25 of the intro (a Mix's: `AT[4]`, 2 bars after
  the hand-over) and out from `SONG_HATS_OUT` 0.8 of the outro; `en_song_in/out` give the Song page's picture the
  same (and the kick to the outro's end). Hand-over gap now ~7 bars. All `EN_COLD`. The test checks `en_fader[4]`
  and `en_mx_db[4]`: no bar without hats in Endless, at most 16 in a song.
- Still out with Kick on Four: a Break (Motion 70 and up, `lay_kick = 0`), the Drop's build (`EN_PF_KICKDROP`),
  mutes and Cut. The Berlin recipes all have Kick density 100 and Motion 10-60.
- Next (plan, Ugo approved 2026-12-11): Pickup, Roll and Shape (kick filter in intros/outros, rumble per phrase):
  see the plan doc linked from the PR.
- Test: `tests/host/steady_kick_test.c` (run_tests.sh `steady-kick`): each Berlin recipe 5 min at its Motion, at
  Motion 69 / Vary 100 / Energy -50, and as a whole Song (P_SMODE 1, intro to outro), `en_lane[1] == 0x1111` all
  through every bar. ~80 s.
- All in `EN_COLD` code: no fast-code cost.
- Renders (before/after, 3 min, engine only): `/mnt/project-files/bln1-audio/steady-kick/`.

## A Set's hand-over on Four (2026-12-22)

`song_tick` raised `en_tr_cue` once every part was silent, or at `song_be`. On Four the kick never leaves, so it was
always the latter: the app's `en_trans_go()` missed that downbeat, the restart came a bar later and the kick faded out
over it. With `KICK_STEADY()` the cue is now 3 sixteenths before `song_be` (after the last beat's kick). A Segue's new kick
starts at full level too (`song_start`; it faded in over 2 bars). Test: `tests/scenarios/blnmixkick.amb`.
