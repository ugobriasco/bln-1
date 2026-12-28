# The Play page: the keys as a synth (agent notes)

Ugo, 2026-12-19 and 2026-12-21: "a synthesizer for getting notes"; "use the keyboard of the FM-1 to play synth, all chord
sounds, some typical synth distortions with knobs, if the RAM allows it". Mock approved:
`/mnt/project-files/bln1-site/keys/synth-play-mock-v2.png` (project files).

## Where it lives

- `V_SYNTH` (view 36, the last), page name "Play". SEL on the Arrangement page (V_PERF) again opens it; SEL there goes back
  to V_PERF; any page button leaves it as it leaves the Arrangement page (`ui.perf` stays 1 on it, `perf_from` kept).
  Before, a second SEL did nothing, so no key lost a job. (S3, black 8, was free then: Rebuild since 2026-12-22.)
- Keys: `syn_key` (ui.c), checked after BLN Web Studio's instrument window and before the Pattern page. Key 0 = F3 =
  MIDI 53, + 12 x `ui.syn_oct` (OCT- / OCT+ on the page via `oct_step`, -2..+2). The note each key started is kept in
  `ui.syn_kn[]`, so an octave change while held still releases the right note.
- Knobs `K_SYVOICE, K_SYCUT, K_SYDRIVE, K_SYCRUSH` on KNOB 1-4; `K_SYRES` on ALGORITHM, `K_SYLEVEL` on PRESETS (2 a click
  each; Ugo's choice 2026-12-21: PRESETS doesn't change the piece on the Play pages). `V_SYNTH2` (view 37, "Play 2", SEL once more; SEL there back to V_PERF): `K_SYRES, K_SYSYNC, K_SYLOOP,
  K_SYLEVEL`. `syn_page(v)` is either page: keys, OCT, ALGORITHM, PRESETS, lights and REC act on both. Values in `ui.syn[EN_NSY]`
  (EN_SY_* order: the K_SY* codes in the same order), never saved, like the master EQ. Defaults Saws / 60 / 30 / 0 / 0 /
  Level 60 / Sync Off / Loop 2 bars (ui_init and amb.c `syn_k` agree).
- Engine on/off (`ui.syn_eng`, `syn_engine`): on when a Play page opens or MIDI channel 2 plays; off (syn_tick) once no
  Play page is open, MIDI channel 2 has rested 4 s and the loop is empty. So a loop plays on off the pages.
- REC on a Play page: a tap `syn_rec_tap` -> `en_synth(EN_SY_REC, 1)` (dub hold untouched); held 1 s (`SYN_CLEAR_HOLD`,
  in syn_tick) -> `en_synth(EN_SY_REC, 0)`, cleared. `rec_tick` (REC held = momentary dub hold) skips the Play pages.
  REC's light there: fast blink armed, lit recording / on top, slow blink looping. `draw_loop` draws the steps (y 22,
  over the spectrum's tops) while the loop isn't empty.
- Arrangement page row SYN (Ugo 2026-12-21): `EN_MT_SYN` (before `EN_MT_MASTER`, so EN_NMETER 8): render's chord
  peak goes to it while `syn_on` (CHD then the resting chord, ~silent). UI rows 12 px apart, 8 high (were 14/10);
  `mt_mark` SYN = `ui.syn[EN_SY_LEVEL]`, `mt_state` 2 muted / 1 off. Mute: OCT- and OCT+ together on a Play page
  (`oct_mute`), `ui.syn_mute`: the engine gets Level 0, the knob keeps its value. Since 2026-12-22 white 2 on the
  Arrangement page mutes it too, held its strip, and black 1 twice throws it (effect-keys-and-screen.md).
- Lights: SEL blinking, the keys of the chord playing lit (pitch classes of `en_chord[]`, which the engine keeps
  updating while the synth has the stab voices; Ugo's choice 2026-12-21, the scale lit nearly every white key), held
  keys dark.
- MIDI in, channel 2 (0x91 / 0x81): `syn_midi`, any page. Off the page it turns the synth on (`ui.syn_mon`) and back off
  4 s after the last note is let go (`syn_tick`, SYN_MIDI_REST). Channel 1 is still the scale and the CC map.

## Engine (`amb.c`)

- API: `en_synth(-1, on)`, `en_synth(k, v)` (a knob), `en_synth_note(n, on)`; commands C_SYN and C_SYNOTE (5-bit command
  field: 28 of 32 used now).
- (Since 2026-12-27, Ugo: chord and synth together) The synth is a **second set** of the chord engine's state: the
  globals (`stab[]`, `cfm[]`, `cvoice`, `cut_base`, `st_*`, `rotor`, `click`, `gate_g`, `syn_dv/dm`, `cr_*`) are the
  chord's; the synth's copy lives in `syn_sv` (the `SYN_SWAP` X-macro list) and `syn_swap()` (cold, a byte swap) puts it in
  around the C_SYN / C_SYNOTE commands, `syn_tick`, and a second `render_stabs` call each block while `syn_live`
  (`syn_r` = 1: the synth's level, Reso, Attack, Env, filter kind; no chord LFO; `en_syn_level`/`en_syn_note[]`
  instead of the pads). `gate_ctr` is saved around it. The chord is never touched by the synth: `stab_fire` and the
  voicing run as ever, so nothing needs restoring on `syn_set(0)`. CPU: render_stabs twice while the synth plays.
- The UI mutes the chord (`ui.mutes` EN_M_CHORD, `ui.syn_cm`) when a Play page opens the synth engine, and unmutes it
  in `syn_engine(0)` if it did. White 1 on the Arrangement page unmutes it meanwhile: both play. MIDI ch 2 alone
  doesn't mute.
- Envelope (Play 3): Attack = the strike smoothing `syn_att` (rise only: falling uses 0.3, `atd`); `syn_adsr()` (cold,
  each block, synth set in) moves `syn_ph` 0 attack -> 1 decay (`st_dec` = `syn_dk`) once `st_amp` >= 0.85 `st_env` ->
  2 sustain (`st_env` = `syn_sus`, `st_dec` 1); all keys let go -> 3 (`syn_rk`). `syn_set(0)` lets the tail ring out on
  `syn_rk`, `syn_live` cleared once silent. Times: Attack 1 ms x 2000^(v/100); Decay, Release 10 ms x 400^(v/100);
  Sustain 0.9 v/100. The filter's envelope time `st_ft` = 0.5 Decay + 20 ms.
- Filter kind (Play 2): `yl = fl v2 + fb k v1 + fh (l - k v1 - v2)` on the SVF's low, band, high (EN_SYF_*: Low 1,0,0;
  Band 0,1,0 (unity peak); High 0,0,1; Notch 1,0,1). Env: `syn_fe` = 0.05 Env octaves replaces CV.fenv x P_CENV.
- Notes: `syn_held[8]`, oldest first; the newest four sound, voice i on `held[nh - m + i % m]` (one note: all four in
  unison; two: two each). A new note strikes (`st_env` 0.9, `st_fenv` 1); a release re-shares the voices without a strike;
  held, `st_dec` = 1 (sustain); all let go, the voice's release (0.35 s x its CV.dec).
- FM voices (Keys, Bell) use the piece's FM page (P_CFRAT, P_CFDEC, P_CALG, P_CFB). The piece's sweep, LFO, the song's
  filter moves and Env (P_CENV) still move the synth's filter: it plays in the piece's room.
- With the synth never on, the chord is bit for bit as before (`syn_r` 0: the old expressions).
- `quiet()` (panic, stop) drops the held notes.

## Sync and the loop (`amb.c`, all EN_COLD, from `tick()` each sixteenth: `syn_tick`)

- Notes from the keys and MIDI go through `syn_play` (C_SYNOTE). Sync Off, or stopped: at once. Sync on and playing: a
  press waits in `syn_pon`, a release in `syn_poff`; a key let go before its note sounded goes into `syn_early` and is
  released one Sync point after it sounds. DIV 1, 2, 4 sixteenths (1/16, 8th, Beat). Lists of 8.
- Loop: `syn_ev[96][2]` (step, note | 0x80 release). States EN_SL_*: EMPTY -> (REC) ARMED -> next bar's downbeat REC
  (`syn_cur` 0) -> a whole pass -> LOOP; REC while looping -> DUB for one pass (`syn_dub_left`); REC while REC or DUB ->
  LOOP now. `syn_close` adds a release at the pass's end for any note still open, so nothing hangs. Notes record as they
  actually sound (after Sync), on `syn_cur`. Playback skips while REC (first pass). After a stop, `syn_cur` snaps back to
  the bar's line on the next downbeat. Loop length (16 << Loop) can change while it loops: steps past it go unheard.
- Tidy (2026-12-27): `syn_rec` rounds to the nearest sixteenth (`pulse`); `syn_close` ends with `syn_tidy()`: each on
  paired with its pitch's next off (a length), the start snapped to the nearest Sync grid point (DIV[sync], 1/16 when
  Off), the length rounded to the grid (g .. len-1), the same pitch on one start merged (longer kept), a note cut where
  its pitch starts again; events rebuilt offs first, then ons; `en_syn_steps` recomputed.
- `syn_set(0)` (the engine's synth off) clears the loop. UI mirrors: `en_syn_loop`, `en_syn_step`, `en_syn_len`,
  `en_syn_nev`, `en_syn_steps[8]` (a bit a step where a note starts). RAM ~230 B.
- Level: after the soft clip, in `syn_dm` (x (Level/60)^2): no hot-path change.

- BLN Studio keeps the loop with its song (Ugo, 2026-12-27: "Studio should save songs only in the local machine. Porting sets
  into fm-1 will be handled afterwards"): browser build only (`EN_WEB`), the FM-1's image is unchanged. `web_syn()` gives
  the knobs and the events once they changed (not while recording), `web_syn_put()` puts others in, in step with the song
  (`en_bars` is the *next* sixteenth's number); the worklet's `synput` in, `syn` and `song` on its frames out, from the first `synput` on.
  An id goes in and comes back, so a song left behind isn't given the next one's. Test: `tests/host/emu_syn_test.mjs`.

## Hot path cost

Only `render_stabs` changed: the level (`syn_on ? syn_g : ...`), Reso (`syn_on ? syn_xr : xr`), the soft clip's in/out
gains now variables (`syn_dv`, `syn_dm`), and the crusher after it (one branch when off). x86 `gcc -Os
-ffunction-sections`: render_stabs 3,810 -> 3,904 B (+94). On the device it was +460 B and FAST overflowed by 48 B
(site run of 6383f14, no dev firmware); the UI's command wrappers (`en_set` .. `en_synth_note`, not `en_clock`) went
`EN_COLD` to make room. RAM: about 70 B (amb.c statics, ui fields).

- Drive: `syn_dv = 3 (1 + 15 d^2)`, `syn_dm = 0.4 (1 - 0.45 d)`, d = Drive / 100.
- Crush: hold step `2^(-6c)` a sample (to 689 Hz), levels `2^(12 - 9c)` (4096 to 8), truncated; c = Crush / 100.
- Level: `syn_g = 0.4 x CV.gain` (not the chord's fader or the song's: the synth isn't faded by an intro or an outro).

## Tests and demo

- `tests/scenarios/synth-tidy.amb` (the tidy: `expect synsteps`), `synth-chord.amb` (envelope levels, filter kinds,
  the chord muted on Play, white 1 back with a loop playing, unmuted after; `expect syn_level`, `synnoteN`, `meterN`).
- `tests/scenarios/synth.amb`: the page, unison and sharing (`expect synnoteN`), release, OCT, knobs,
  ALGORITHM Reso, PRESETS Level, Play 2, Sync, the loop (`expect synloop`, `synnev`): armed, recording, looping, playing on off the
  page, cleared; MIDI channel 2 from the Arrangement page (on Sync's eighths), channel 1 still the scale. `perform.amb`: SEL again = view 36.
- Demo: `/mnt/project-files/bln1-audio/play-synth/loop-demo.mp3` (a 2-bar riff on 8th Sync looped, then Drive, Crush,
  Organ, Bell over it, then cleared) and `synth-demo.mp3` (Ufer, a riff: Saws, Drive, Crush, Keys, Organ chords
  with Reso, Bell with Drive and Crush).

## Not done (ideas)

- Saving the synth's settings or the loop (a GLOB field or a piece's params: a format bump).
- Velocity: the FM-1's keys have none; MIDI velocity is ignored (all 0.9).
- A wavefolder: left out for the fast-code budget.
