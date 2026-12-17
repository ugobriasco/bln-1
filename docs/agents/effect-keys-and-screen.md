# Effect keys white 13-16 and the fixed spectrum (agent notes)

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
  Ripples/specks/tape code is still compiled but unreachable from draw_main (gc-sections drops the functions; their
  statics and `ripples_take`/`echo_take`/`tape_clock` per frame remain: a further RAM/CPU reclaim if needed).
  host/stems.c's S_SCOPE stem draws the spectrum.
- ALGORITHM's last `else` (the screen view) removed: off a layer/Chords/Noise/LFO/glide/Pattern/Setup/Drop page it
  does nothing and says nothing. Scenarios: screen.amb (rewritten), reader.amb, voices.amb use `said_none SCREEN`.
- docs/img shots re-rendered from tests/listen/shots.amb (screen-scope.png, screen-tape.png removed).
