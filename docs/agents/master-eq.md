# Master EQ (agent notes)

Ugo's ask (2026-12-11): "change bass/mid/high like in a mixer". Mock approved first
(the hold-white-7 strip). For playing, like a DJ mixer: never saved.

## Engine (`firmware/src/dsp/amb.c`)

- API: `en_eq(band, v)` (`EN_EQ_LOW/MID/HIGH`, v -50..50), posted as `C_EQ` (b = v + 50).
  `en_eq_gain(v)` (cold) maps a knob to a gain: v ≥ 0 → +6 dB at 50 (`fm_db2lin(v*6/50)`); v < 0 →
  `(1 + v/50)^2` (-3.9 dB at -10, -12 at -25, -28 at -40, 0 at -50 = Kill).
- DSP (`eq_side`, noinline, fast): LR2 crossovers (TPT SVF, k = 2), A at 250 Hz, B at 2.5 kHz.
  low = LP_A; R = -HP_A; mid = LP_B(R); high = -HP_B(R); low through B's first-order allpass
  (`eq_apc = (g-1)/(g+1)`, g = tan(pi fc/fs)), so low+mid+high is an allpass: flat magnitude.
- Placement: `render_chunk`, after the master filter (`mfx`), before Stutter and the master meter, so
  MST shows the EQ'd level. The kick (kickb) is already in the sum there.
- `eq_ctl(n)` (cold, once a chunk, only while `eq_on` or a knob is off 0): gains eased linearly per
  sample over ~20 ms; `eq_w` crossfades dry/EQ in and out (the allpass phase against the dry would
  click). All three at 0 and faded out → `eq_on = 0`: the path isn't run, output bit-identical to
  before.
- Kill depth measured on the host (Low at -50, Ufer-ish material): 30-80 Hz about -24 dB, 80-150 Hz
  about -18 dB (12 dB/oct slopes). LR4 would be steeper but doubles the SVFs.
- Fast code: x86 `gcc -Os -ffunction-sections` delta was about +490 B (eq_side 255). The real AC79
  number only shows in the release build's size summary; budget before this was ~920 B.

## UI (`firmware/src/app/ui.c`)

- White 8 (F4, `PERF_EQKEY` 12; white 7 until 2026-12-22) on the Arrangement page is strip 7, `SP_EQ` (NSTRIP 8): held → `V_STRIP`
  with `STRIP_PAR[SP_EQ] = {K_EQLO, K_EQMID, K_EQHI, K_NONE}`; labels/help from `EQ_LABEL`/`EQ_HELP`
  through `klabel`/`khelp`. The MST meter row lights (row index 7, `EN_MT_MASTER`: strips are numbered as `EN_MT_*`). Tap: a "MASTER EQ / hold" card.
- `ui.eq[3]`: not saved, kept across piece changes, 0 at boot. Knob text: dB ("+3", "-12", "Kill").
  Knob kind forced to KK_RING (the text turns to "Kill" at -50).
- Arrangement rule: orange "EQ" tag at its right while any band is off 0.
- MIDI CC 30, 31, 32 → Low, Mid, High (64 flat, 0 Kill).
- White 8 lit on the Arrangement page (dark while held).

## Docs touched

MANUAL (arrangement section, keys table, MIDI table), README controls table, `web/emu/index.html`
(help + SEL tip), `docs/cheatsheets/arrangement.html` (+ PDF/thumb), `docs/guide/guide.json` task
`eq`, `docs/img/screen-eq.png` (last shot in `tests/listen/shots.amb`, run with `amb_host_bln`).
