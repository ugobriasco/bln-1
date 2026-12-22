# Scenes (S1-S3, Drop 1-4), called movements until 2026-12-22

Renamed by Ugo so they don't read as the moves (Echo, Open, Shut, Cut: held). Everything a person reads says scene and
S1-S3; the code keeps its names (`en_move`, `EN_MV_*`, `mkey_*`, `PERF_MKEY`), and this file its name.

Ugo (2026-12-15): "a movement does not simply apply an active filter to the track but puts an organic composition in
it with a certain duration". A movement is a short arrangement of the piece's own layers, then the piece takes over.
Plan doc (Claude Doc): https://claude.ai/artifact/2ujqLrqWnzvDnho1Vhqf1X. Phase 1 (PR 51): engine + keys + ready-mades.
Ugo 2026-12-16 ("not happy, want different Drop variations with some structure"; picked "full sections,
phrase-locked"): every drop is one 32-bar frame from the next phrase downbeat: breakdown 16, build 8, drop 8, each
drop its own flavour in all three. Slam is now a table movement too (the old cl_arm Drop is only en_climax).
Phase 2: on-device grid editor (Drop page) and custom slots (save format 48). Phase 3: site editor + Web MIDI send.

## Engine (firmware/src/dsp/amb.c, "movements" section before bar_start; all EN_COLD)
- `MV[EN_NMV]` const table: `mv_def_t {bar, desc, n, b[MV_MAXB=9]}`; `bar` 1 = starts on the next bar (none does since Gate went), else
  the next phrase downbeat; `desc` 1 = the descent (ds_*) starts at its landing.
- Block `mv_blk_t`: bars; lay[6] in EN_M_* order (MV_O/T/I/F); build (MB_NONE/RISE/ROLL/FERM, arg = fermata beats
  1-3, or 4: the whole bar, the next block lands, the chord struck alone in it raised); f0/f1 DJ-filter offset swept over the block (on top of `mac_u[EN_MAC_FILTER]`, written to `mac[]` per 16th
  in `mv_tick`); space MS_OWN/DRY/WASH/ECHO (ECHO: the melodic parts' echo sends and the feedback up,
  no macros, so the chord stays itself); tell (1-3 `uk_strike(U)`, 4 `stab_fire` thrown) on beat tbeat of the block's
  first bar; hit (1: crash + chord struck on the downbeat; 2: the chord, no crash,
  the descent if `desc`); drv (Drive raised by 0..50 for the block, on top of `mac_u`, let go in `mv_end`); fx (EN_FX_* + 1, OR'd into `fxm`).
- Levels and sends ride the dub mixer (`mx_t/mx_r/mx_c`, MX_LV/EC/PL/FB): melodic parts glide over 2 bars (out
  -40 dB, thin -8, full +12; pings/noise full +8), drums at once (out = mute bit in `mv_q`, thin -6, kick thin -4,
  full +2). While `mv_on`, `mixer_tick` skips its rides and Motion's moves. WASH also sets macros Energy +25 and
  Dub +30 (more, longer stabs: the chord becomes a pad); DRY Dub -25. `mv_end` glides everything home (2 bars).
- `mutes = mutes_u | mv_q`, `fxm = fx_u | mv_fx` (C_MUTE / C_FX now write the `_u` halves).
- Builds reuse the Drop's: `cl_on`, `cl_b0..cl_b1` (riser, filter opening, echo swell, kick HP with Shape); a run of
  consecutive build blocks is one build (cl_b1 = end of the run). Clap roll only with MB_ROLL (`mv_roll`). `cl_pf`
  stays 0: the lay rows decide kick/bass.
- `mv_bar(pb)` runs first in bar_start (returns "landing" -> drop_now); the old Drop landing/arming only when !mv_on.
  Phrase bar 7: sec_next forced Full, no fill. No kick drop-outs while on. Ends in a song's outro/end, at stop
  (play_stop), at a Transition restart.
- Fermata: the block mutes everything (`mv_q` 0x3F) and `mv_tick` lands at step 4*arg (levels, crash, chord via
  en_stab_pat, descent from that bar).
- `EN_MV_SLAM` is a table entry like the others (since 2026-12-16); the old cl_arm Drop only via en_climax/C_CLIMAX.
- API (amb.h): `en_move(m)` (C_MOVE): arm / again while playing -> `mv_jump` to `en_mv_last(m)` on the next bar (the
  last block, or the hit-2 landing right before it) / again there or while armed -> off; another movement ends the current one. `en_mv_drop(recipe, pick)`
  = the per-group table (Drop 1 = `MV_D1`: Impact everywhere, Slam in DUB-1 builds so old tests keep the Drop; then rolling: Raster,
  Klettern, Floss, Spaeti; hard: Tresor, Stahl, Hart, Rost; deep: Ufer, Glas, Frost, Dunkel). State: en_mv_state (0/1 armed/2/3 landed
  bar), en_mv, en_mv_blk, en_mv_left. `en_mv_bars`, `en_mv_last`.
- S2 Tunnel, S3 Rebuild (Ugo 2026-12-22: "a long movement similar to a drop", "a cleaner drop without the increasing
  noise"; "replace Gate with tunnel, add rebuild"): 32 bars, no MB_RISE/ROLL, no crash, no descent, the kick out for
  the one bar before the landing. The noise is not in the DJ filter's low-pass (Shut), so Tunnel takes it out by level.
  EN_FX_GATE stays for cues.

- Impact (Ugo 2026-12-22: S1 "the most powerful and energetic scene of the 3", "not a fan of dirty drops") took
  Rolling's place (EN_MV index 0). Its power is Drive at its top on the drop, not a riser or a crash.
  Fermata, Fake-Out and Anti-Drop cleaned the same day ("Keep the old ones, cleaned"): `MV_BC` for their build (no
  cl_on: filter, pings, hats, Drive 10 then 25), hit 2. Only Slam (DUB-1 builds) and en_climax still use the riser,
  the clap roll, the crash and Shape's kick sweep in a build.

## UI (firmware/src/app/ui.c)
- `PERF_MKEY {13,15,17}` = black 6-8. `perf_mkey`: down records; release = tap (`mkey_fire`), S1 held >= DKEY_HOLD
  alone = outro. S1 held + white 1-4 (`drop_pick`) = Drop 1-4, stored in `proj.values` bits 2-3 (global, saved with
  GLOB, no format change), marks the hold used (no tap on release).
- S2 = EN_MV_TUNNEL, S3 = EN_MV_REBUILD (`mkey_move`), every preset the same. Lights: blinking armed/playing, dark on the landing bar
  (`mkey_state`: en_mv_state, else en_cl_state).
- Gate left PERF_FX (PERF_NF 5); the Wail left PERF_SKEY (3 keys, siren = i + 1).

## Tests and renders
- tests/scenarios/blnmoves.amb (BLN build): Impact's blocks and lanes, the pick, Fake-Out jump + descent, Fermata
  landing on beat 3, Tunnel through, Rebuild jumped to its landing, outro. Host expects: mvstate, mv, mvblk, mvleft, basslane.
- perform.amb / sirens.amb / effects.amb lost the Wail and Gate keys. blndrop.amb / blndescent.amb (DUB-1 build) test Slam's 32 bars and the descent from its landing.
- Renders: /mnt/project-files/bln1-audio/movements/frame-32/ (Floss 124 BPM, Tresor 132), the 2026-12-15 ones in firmware/. Loudness per bar: full ~-15 dBFS,
  breakdowns -16..-24, builds -18..-23, landing -13.
