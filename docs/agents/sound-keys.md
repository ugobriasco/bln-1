# Sound keys U1-U3 (agent notes)

Ugo's live-panel layout (2026-12-14): Arrangement page black 6-8 = movement keys M1-M3 (the movements thread:
M1 Drop, Gate a ready-made movement, the Wail's key M3), black 9-11 = the sound keys U1-U3, every one synced to the
beat and the key. Whoop, Hi-lo and the Laser are gone; their keys and saved slots are U1-U3. Since the movements PR
(docs/agents/movements.md) black 7 is M2 (Gate as a movement) and black 8 is M3: the Wail has no key; proj.sir row 0
and sir_ctl stay for a set's cues (CUE_SIREN 0). In ui.c PERF_SKEY has 3 keys, key i plays siren i + 1.

## Storage: the sirens' slots, no format bump

- `proj.sir[EN_NSIR][EN_NSK]` (format 34, GLOB `sir`) keeps its shape: row 0 the Wail, rows 1-3 U1-U3
  (`EN_SIR_U1..U3`, `en_sir_user(s)`). A sound key's knobs: `EN_UK_SOUND, EN_UK_PITCH, EN_UK_SYNC, EN_UK_ECHO`
  (slots 0-3, display order on its page).
- Defaults (`SIR_DEF`): U1 Squelch / 0 / 8th / 90 (Ugo 2026-12-19, after Kalkbrenner's Altes Kamuffel; Tom
  2026-12-16, Anvil before), U2 Steam / 0 / 8th / 25, U3 Boom / 0 / Bar / 20.
- Old saves and sets: `sir_clamp` (project.c) turns a row equal to the old Whoop/Hi-lo/Laser defaults into the U
  defaults (no collision: those rows are out of range as U values), then clamps. Tweaked old sirens just clamp.
- An older firmware (0.0.9) reading a newer set clamps the U values as siren knobs: harmless.

## Engine (`amb.c`, all `EN_COLD`: no fast code)

- `US[EN_NUS]`: Tom, Steam, Boom, Clank, Spark, Press, Ratchet, Stab, Shot, Clap, Perc, Blip, Ride, Snare, Bell, Squelch (Tom took Anvil's index 0, so an old save's
  Anvil plays the Tom; the rest appended, flash only). `rgap` a restrike's gap (Clap's flams, 11 ms; 0 = a 1/32),
  `lpf` a two-pole low-pass per voice in Hz, moved with Pitch (Squelch 700 Hz; 0 = none). Each an FM pair (ratio, index falling over
  `mdec`), a band-passed noise (TPT SVF band-pass, the riser's form), its own decays, a pitch drop (`pdrop`
  semitones over `pdec`: Boom, Press), `rep` restrikes a 1/32 apart (Ratchet). Register `reg` with the key's root
  at or above (as the sirens), Pitch on the key's notes (`en_sir_eff`), the noise band moved with the pitch.
- `uk[EN_NUK]`: a voice per key (they sound together, with the Wail). `uk_cmd` (from `sir_cmd`): TAP arms when
  playing (`en_uk_armed`), strikes at once when stopped; HOLD sets `held` (`uk_held` mask); OFF clears it.
- `uk_tick(st)` from `tick()` each swung sixteenth: armed or held keys strike when `st % {1,2,4,16}[sync] == 0`.
- `uk_render(n)` from `render_chunk` while `en_uk_on`: per voice, pitch glided per chunk, into mixl/mixr and esend
  (`Echo / 50`). Off at -60 dB. `quiet()` (panic, stop paths) clears them.
- `en_sir_on`: 1 while the Wail's gate is open, else the last struck sound key still sounding (its siren index + 1).
  `en_uk_on` / `en_uk_armed` bitmasks for the lights (dark sounding, blinking armed).
- The Wail-only `sir_ctl` lost the Whoop/Hi-lo/Laser branches: the fast code went down, not up.
- CPU: three voices at most, each two sine lookups and one SVF a sample, in flash. Not measured on the device yet:
  check the release build's size line and listen for dropouts with all three held on 1/16.

## UI (`ui.c`)

- Same keys and paths as the sirens (`PERF_SKEY`, `perf_siren`, `strip_tick`, `V_SIREN`). For `sir_page >= 1` the
  page header says SOUND KEY, labels `UK_LABEL` (klabel, knob_name), help `SIR_HELP[1..3]`, tap/hold cards
  `uk_card()` ("Tom, on the next beat" / "Tom, every beat").

## Tests and tools

- Scenarios: sirens.amb (pages, knobs, saves), perform.amb (arming, sync, voices together; `expect ukon`,
  `expect ukarmed` in amb_host). amb_test.c: sync timing, held 8ths 0.25 s apart at 120, stopped = at once, panic,
  every sound's peak.
- host/en_render: `siren=1@T` taps U1, `sirknob=1:0:N` its Sound. Renders: /mnt/project-files/bln1-audio/sound-keys/, the
  Tom/Stab/Shot against the Anvil in /mnt/project-files/bln1-audio/sel-keys/.
- After label/help changes: `python3 tools/gen_cue_tables.py` (web/bln1cuetables.js; the Studio's Perform page and
  the cue editor read the keys from it). tools/cues_film.py names U1-U3.
