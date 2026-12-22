# Effect keys white 13-16 and the fixed spectrum (agent notes)

## The SEL key map since 2026-12-22 (Ugo)

Four effects, no more ("definitively I want 4"); the synth a part, after the chord; the kick before the hats on the blacks.

- White 1-7: chord, synth (`PERF_SYNKEY` 2), pings, bass, kick, hats, noise. `PERF_KEY[0..5]` are the six parts' keys (part
  numbers unchanged: `EN_M_*`), the synth its own branch in `perf_key` (strip `SP_SYN` 6: Level, Cutoff, Drive, Crush).
- White 8 EQ (`PERF_EQKEY` 12). White 9-12 Echo, Open, Shut, Cut. White 13-16 `PERF_FX`: Riser, False stop (Freeze until later that day), Wash, Stutter.
- Black 1-5: chord, pings, bass, kick, hats (`PERF_BPART` = the part's number now).
- Black 1 twice within `DCLK_MS` (250 ms) while `ui.syn_eng`: `perf_syn_throw`, the chord's `EN_PF_THROW` (the synth has the
  chord's voices, so `ch_thr` throws it: no engine change). Held till release, at least a beat (`ui.syth_t`). The first
  tap's solo waits in `ui.dclk_t` (strip_tick), only while the synth is on. Leaving the page clears both.
- `syn_level()`: the Level sent to the engine, 0 when muted or soloed out (the chord's solo keeps it).
- Meter rows in the whites' order: `mt_y` maps `EN_MT_*` to rows (the enum is unchanged).
- The Drop pick (S1 held + white 1-4) is tested before the synth's and the EQ's keys, and by `STEP_KEY`, not `PERF_KEY`.
- Pump stays in the engine for sets' cues only, as Time x2. All 16 `EN_FX_*` are still there: swapping which four sit on
  the keys from the Web Studio needs only four stored choices (a GLOB format change), no engine code.
- **False stop** (`EN_FX_STOP`, Ugo: "it stops until I hold ... could replace the FREEZE effect"): took `EN_FX_FREEZE`'s bit
  (10; `C_FX` has 16, all used) and Freeze's cloud code is gone. One set has a Freeze cue (`sets/dub1/winter-set.bln1`, DUB-1's
  own); releases play no cues (`BLN1_CUES` 0), so nothing changes today, but turned on, that cue would be a False stop. `en_freeze` (dub hold: REC, `CUE_HOLD`, the preset blend) is separate, unchanged.
  - `amb.c` `stop_cmd` (edges of the bit, from `C_FX`), `stop_tick` (each 16th, from `tick`), `stop_land`, `stop_off`
    (`play_stop`); all EN_COLD. State `en_stop_st` (`EN_ST_OFF/HELD/LAND`). Mutes: `mutes_set()` = by hand | scene | stop.
  - Press: no part strikes from the next 16th; the bass gate and the synth loop's notes let go; the echo and plate ring. The chord
    alone, thrown, +15 dB (`fs_g`, one multiply in `render_stabs`), 2 beats from the beat nearest the press (not with the synth on).
  - Release: kick, chord and crash on the next beat; within half a 16th after a beat, at once. A scene, song and bars run on under
    it; a Drop's riser and landing crash are silent meanwhile, the ghost duck off.
  - Unused, the output is bit-identical to before. Tests: `tests/host/false_stop_test.c`, `tests/scenarios/falsestop.amb`.
- Below: the history. Key numbers there are the ones of their time.

Ugo, 2026-12-16: Tape stop and Time x2 off the Arrangement page (SEL), "something much more techno prog" in their
place; the ALGORITHM knob no longer changes the screen (kept free for later), the screen fixed on the spectrum.

## Effect keys (`ui.c` PERF_FX, PERF_NAME)

- White 13-16 = `EN_FX_RISER, EN_FX_FREEZE, EN_FX_PUMP, EN_FX_STUTTER` (white 12 Wash). Riser is the grid's riser
  (`fx_ctl`, `render_fx`: band-passed noise up 1.5 octaves a second), already used by the Drop's build.
- `EN_FX_PUMP` took `EN_FX_TAPESTOP`'s bit (2): `C_FX` carries 16 bits and all 16 were used. A set's old Tape stop
  cue now pumps (cues_film.py, bln1cuetables.js name it Pump). Tape stop's engine code (`fx_ts`, the fast tape
  easing `fx_ek`) is gone: fast code down, RAM -8 B net.
- Time x2 stays in the engine (`EN_FX_TIME`) for sets' cues only; no key plays it.
- Pump (`pump_ctl`, EN_COLD, called from `fx_ctl` only while held or easing): eases `fx_pump` in ~0.15 s, out ~0.6 s;
  `duck_depth`/`duck_mc` = the piece's (`duck_dep0`/`duck_mc0`, set by P_DUCK) towards Duck 100 (0.75 / 1.0: music
  -12 dB, bass -20 dB); `duck_rel` 0.13 s -> 0.3 s; the step's ghost duck full (1.0) on every beat while pumped. The
  per-sample loop is unchanged. Measured on Ufer with kick/hats/noise muted: mean -2.7 dB, beat-to-beat spread +4.7 dB.
- Renders (en_render `fx=15@T0-T1` Riser, `fx=2@T0-T1` Pump): /mnt/project-files/bln1-audio/sel-keys/.

## The screen (`ui.c`, `app.h`)

- `ui_screen_ok()` returns 2 (SCR_SPEC) for any stored value: old saves and sets with ripples/scope/tape load as
  the spectrum; proj.screen and slot screens are still stored (no format change).
- draw_main's middle: the LFO/glide/FM/filter pages keep their pictures, every other page `draw_spec()`. The chord's
  name always small at the top. `draw_scope` and its ~1 KB of static buffers deleted (RAM freed on the device).
  (2026-12-21, Ugo: "we don't need those screens anymore") the ripples, specks and tape code and state removed too:
  `rip[]`, `epk[]`, `spk[]`, `ripples_take`/`echo_take`/`specks_take`, `draw_ripples`/`draw_specks`/`draw_orbits`/
  `draw_tape`/`tp_reel`, and the engine's scope tap (`en_scope[256]`, `en_scope_w`, its per-sample sum). `tape_clock`
  stays (the strip's time). `en_echo_pk` is now the last block's echo peak (the host's transition log reads it).
  host/stems.c lost its ripples/specks/scope/tape stems (13 left); amb_host's `scopepk` reads the spectrum's buffer.
  host/stems.c's S_SCOPE stem draws the spectrum.
- ALGORITHM's last `else` (the screen view) removed: off a layer/Chords/Noise/LFO/glide/Pattern/Setup/Drop page it
  does nothing and says nothing. Scenarios: screen.amb (rewritten), reader.amb, voices.amb use `said_none SCREEN`.
- docs/img shots re-rendered from tests/listen/shots.amb (screen-scope.png, screen-tape.png removed).

## Drive (ALGORITHM, 2026-12-20)

- Ugo: ALGORITHM = the set's crescendo and climax (more drum groove, denser bass), not BPM. Master action
  `EN_MAC_DRIVE` (amb.h), UI `K_DRIVE` 0..50 shown 0..100, CC 36, not saved.
- `macro()` MOVE: P_DUCK +45, P_SWING +8, P_RUMBLE +25 at 50 (pofs, one offset per param: never put a param that
  another macro already moves, e.g. P_HITS/P_DENSITY of Energy, in Drive's rows).
- `ph_bar`: bass Density raised (all groove notes by mac 40), offbeats 0x4444 from 15, 0x8888 too from 35 (not riffs,
  not Drone). `drive_drums(pb)` at both returns of ph_bar ORs hits onto the bar: shaker 0x5555 (20) / 0xFFFF (35);
  `dr_op` 0x4444 (25), `dr_rim` 0x1010 (30) + 0x0480 ghosts (45), `dr_clap` 0x1010 (38) + roll 0xE000 on pb 7 (45),
  ghost kick step 14 on pb 7 (45). Played under `lay_hats` (song-out parts stay out); shown in en_lane[2..4].
  Drive 0 leaves the RNG order and every hit unchanged. Step code also accents hat offbeats, full ghost duck from 25.
- Unit test: amb_test's Drive block (lanes 5/2/3/4). Renders: /mnt/project-files/bln1-audio/drive/*-crescendo.mp3
  (`en_render ... mac=4:V@T`).
