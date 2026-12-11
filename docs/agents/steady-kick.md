# Steady kick (BLN-1): technical notes for agents

Human-facing description: `docs/MANUAL.md`, "The kick, a few phrases at a time" and Motion's zones.

Ugo (2026-12-11): "the drums vary a lot, we don't have the classic unz unz". With the Drums page's Kick on
**Four**, the kick is four on the floor in every bar.

- `KICK_STEADY()` in `firmware/src/dsp/amb.c`: `par[P_KDENS] >= 90 && pe(P_KDENS) >= 76` (the knob on Four;
  Energy past about -40 lowers the heard value under 76 and lets it go). Always 0 under `-DEN_DUB1_RECIPES`, so
  the DUB-1 test builds (amb_test, reggae_test, the scenarios) behave as before.
- Where it acts: `kick_draw` (a Thin phrase keeps four; its `frand()` draw is still taken so the other random
  streams don't shift), `bar_start` (Motion's kick drop-out `kd_left` cleared, its `mo_u()` draws still taken),
  `fill_cut` (16: a fill leaves the kick alone), `ph_bar` (sparse/busy B bars keep the kick).
- Still out with Kick on Four: a Break (Motion 70 and up, `lay_kick = 0`), the Drop's build (`EN_PF_KICKDROP`), a
  song's intro and outro (`song_kick`), mutes. The Berlin recipes all have Kick density 100 and Motion 10-60.
- Test: `tests/host/steady_kick_test.c` (run_tests.sh `steady-kick`): each Berlin recipe 5 min at its Motion and at
  Motion 69 / Vary 100, `en_lane[1] == 0x1111` all through every bar. ~50 s.
- All in `EN_COLD` code: no fast-code cost.
- Renders (before/after, 3 min, engine only): `/mnt/project-files/bln1-audio/steady-kick/`.
