# MIDI clock sync (agent notes)

Ugo's ask (2026-12-19): "compatible with whatever mixing device is connected, midiwise". Tap tempo and nudge were not
wanted. Test: `tests/host/midi_sync_test.c` (run_tests.sh `midi-sync`).

## Path of a clock byte

- FM-1: `usb.c` `ep1_rx` and `midi_uart.c` `um_byte` put real-time bytes (F8 FA FB FC) into `midi_in_q` with an
  arrival stamp in bits 16..31: `MIDI_STAMP()` from `main.c`, `((TIMER4 >> 11) & 0xFFFF) | 1` (85.3 us units).
  Song Position (F2) goes in as CIN 3 on both (USB used to drop CIN 3, the TRS parser dropped all system common).
- `ui.c` `midi_in` (main loop, so up to a UI frame late) calls `en_clock(msg, stamp)`, or `en_clock(EN_CLK_SPP, 16ths)`.
- `main_fm1.c` `render_block` sets `en_rt_now = ((t0 >> 11) & 0xFFFF) | EN_RT_LIVE` before `en_render`. The engine
  places a tick at `block start - (en_rt_now - stamp) * EN_RT_SAMPLES`. Host and web leave `en_rt_now` 0: ticks
  count as arriving at the drain (worst ~150 samples off; the test checks < 400).

## Engine (`amb.c`, "MIDI clock in")

- The grid always runs on its own timed pulses (`pulse_left`, 6 a sixteenth), also under a clock. Before, ticks
  called `clock_pulse()` directly at block start and `bpm_now`/`step_len` stayed on the Tempo knob, so the echo,
  Swing, glides and LFOs ran at the wrong tempo.
- `xk_tempo`: tempo from the span of the last 24 ticks, eased 1/8 a tick once full. A 10% jump or a 3-tick gap
  restarts the window. Sets `bpm_now`, `step_len = 6 * tick`, `en_bpm`, `en_ext_bpm`; `echo_time()` only when the
  tempo moved > 0.05 BPM. `tempo_set()` uses the measured tempo while `en_ext`.
- `xk_tick`: PLL. Error = tick time minus when our pulse for that tick is due (`ik_cnt` our pulses, `xk_cnt` ticks,
  locked on the first tick after a start). Within 2 pulses: `pulse_left += 0.2 * err`. Beyond: jump, and fire missed
  pulses now (up to 24) so the bar stays in step.
- Transport: Start = `play_start(1)` that waits for the first tick (`xk_first`). `en_ext_pos` = ticks from the
  outside's top (Start sets 0, SPP sets 16ths x 6, -1 unknown). Continue mid-bar (our place not theirs) and PLAY
  with the clock running and the place known arm `en_ext_arm` (2 resumes, 1 from the top) for the next
  `en_ext_pos % 96 == 0`. Stop stops like PLAY off.
- Clock lost (`xk_block`: no tick for max(0.6 s, 8 ticks)): `xk_lost` keeps the measured tempo (playing: `bpm_now`
  unchanged, `par[P_TEMPO]` rounded); `ui.c` `ext_watch` makes it the live tempo (`ui.tlive`).
- `P_MIDI` (Setup's "MIDI", global): 0..3, bit 0 out, bit 1 ignore the clock (`EN_MIDI_OUT`, `EN_MIDI_NOSYNC`).
  Old saves (0, 1) keep Sync on. Names: Sync, Sync+Out, Off, Out.
- Fast code: only the render loop's `timed` test and `ik_cnt++` in `clock_pulse`; the rest is `EN_COLD`. Not
  measured here (no JieLi SDK): check the release size summary.

## UI and emulator

- Key page Tempo shows "128.4 EXT" while following. Card and speech "PLAY · on the clock's bar" when armed.
- `web/emu/index.html` passes F2 through Web MIDI; the emulator has no stamps.
