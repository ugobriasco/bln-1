// SPDX-License-Identifier: GPL-3.0-only
// The browser build in Node: what BLN Studio's Clips need of it. Pings and Bass of 4 bars (web_notes), which a set can't
// hold: played whole and on their steps, bar after bar, also when the set is put in again while it plays, and only by the
// song they are for; and what each part plays, told (web_played), whether it's written or BLN-1's own.
//   node tests/host/emu_clips_test.mjs build/emu/amb.wasm
import fs from "fs";
import * as M from "../../web/studio_model.js";
const wasm = fs.readFileSync(process.argv[2]);
let fails = 0, mem;
const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
const wasi = new Proxy({ clock_time_get: (id, p, out) => { new DataView(mem.buffer).setBigUint64(out, 0n, true); return 0; },
  fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; } }, { get: (t, k) => k in t ? t[k] : () => 0 });
const { instance } = await WebAssembly.instantiate(wasm, { wasi_snapshot_preview1: wasi, env: new Proxy({}, { get: () => () => 0 }) });
const ex = instance.exports; mem = ex.memory;
if (ex._initialize) ex._initialize();
ex.web_master(2800); ex.web_boot();
const wait = (ms) => { for (let i = 0; i < ms * 44.1 / 128; i++) ex.web_render(128); };
const tap = (b) => { ex.web_buttons(b); wait(100); ex.web_buttons(0); wait(100); };
const PLAY = 1 << 10, PINGS = 1, BASS = 2;
const load = (set, k = 0) => { const b = M.saveSet(set); new Uint8Array(mem.buffer, ex.web_set_buf(), b.length).set(b); ex.web_set_piece(k); return ex.web_set_load(b.length); };
const notes = (song, track, steps) => { new Uint8Array(mem.buffer, ex.web_notes_buf(), 64).fill(0).set(steps); ex.web_notes(song, track, steps.length / 16); };
const played = () => { const n = ex.web_played(), w = new Uint32Array(mem.buffer, ex.web_played_buf(), 2 * n); return Array.from({ length: n }, (_, i) => ({ t: w[2 * i] / 16, st: w[2 * i + 1] & 255, n: w[2 * i + 1] >> 8 & 255, x: w[2 * i + 1] >> 16 })); };
const hear = (ms) => { const out = []; for (let i = 0; i < ms; i += 250) { wait(250); out.push(...played()); } return out; };

// a song kept as it is: Endless, nothing varied, one chord
const set = M.openSet(new Uint8Array(fs.readFileSync("sets/hauptraum.bln1"))), P = (name) => M.T.params.findIndex((q) => q.name === name);
for (const p of set.pieces.slice(0, 2)) {
  p.par[M.P_SMODE ?? P("Song mode")] = 0;
  for (const n of ["Vary", "Chord vary", "Pings vary", "Bass vary", "Drums vary", "Pickup"]) p.par[P(n)] = 0;
  p.par[M.PAR.PINGS] = 60; p.par[M.PAR.BASS] = 60; p.par[M.PAR.TEMPO] = 130;
}
const rest = (n) => Array(n).fill(0), at = (n, steps) => rest(n).map((_, i) => steps[i] ?? 0), TIE = 0x7f;
const ping = at(64, { 0: 64, 6: 67, 16: 71, 27: 76, 35: 74, 50: 69, 63: 64 }), bass = at(64, { 2: 64, 3: TIE, 14: 67, 15: TIE, 16: TIE, 17: TIE, 40: 71, 62: 62 });
set.pieces[0].par[P("Pings vary")] = 0;
for (let s = 0; s < 16; s++) { M.setNoteStep(set.pieces[0], "Pings", s, ping[s]); M.setNoteStep(set.pieces[0], "Bass", s, bass[s]); }
wait(500);
if (ex.web_peek(2)) tap(PLAY);
check(load(set) === 0, "a set in");
wait(500); played();
notes(0, PINGS, ping); notes(0, BASS, bass);
tap(PLAY);
const all = hear(20000), want = (steps) => steps.flatMap((b, s) => (b && b !== TIE ? [`${s}:${b}`] : []));
const said = (list, st, from, to) => list.filter((e) => e.st === st && e.t >= from && e.t < to).map((e) => `${e.t - from}:${e.x}`);
const loops = [0, 1].map((i) => i * 64), same = (list, st, steps, froms) => froms.every((f) => String(said(list, st, f, f + 64)) === String(want(steps)));
check(all.some((e) => e.t >= 128), "two times 4 bars heard");
check(same(all, 0x91, ping, loops), `pings: all 4 bars, twice, each note on its step (${said(all, 0x91, 0, 64)})`);
check(same(all, 0x92, bass, loops), `bass: the same (${said(all, 0x92, 0, 64)})`);
const off = all.find((e) => e.st === 0x82 && e.t > 14);
check(off && off.t > 17, `a bass note held over the bar's line (from step 14, let go at ${off && off.t})`);
const kicks = all.filter((e) => e.st === 0x99 && e.n === 36);
check(all.some((e) => e.st === 0x99) && all.some((e) => e.st === 0x90), "the drums and the chord told too");
check(kicks.every((e) => Number.isInteger(e.t)), `the kick on whole sixteenths, as the notes (${kicks.length} of them)`);
const chord = all.find((e) => e.st === 0xb0);
check(!chord || (chord.x & 1 && chord.n < 12), "a chord it goes to: its root and notes");

// put in again while it plays, as the app does after each edit: on the same steps still
const again = [];
for (let i = 0; i < 6; i++) { load(set); again.push(...hear(1750)); }
const t0 = Math.ceil(again[0].t / 64) * 64;
check(same(again, 0x91, ping, [t0]) && same(again, 0x92, bass, [t0]), "the set put in again, six times, while it plays: nothing lost, nothing late");

// another song: its own notes; the first bar changed and the long one not yet: the set's
load(set, 1); hear(1000);
const own = hear(8000);
check(!said(own, 0x92, 0, 1e9).some((x) => x.endsWith(":62")), "another song: not these");
load(set, 0); hear(500); notes(0, PINGS, []); notes(0, BASS, []);
const one = hear(9000), b0 = Math.ceil(one[0].t / 16) * 16;
check([0, 16].every((f) => String(said(one, 0x91, b0 + f, b0 + f + 16)) === String(want(ping.slice(0, 16)))), "taken out: the set's one bar again");

// the Play synth's notes too
ex.web_page(36, 0, 0); hear(250); ex.web_keys(1 << 3); const k = hear(500); ex.web_keys(0); k.push(...hear(500));
check(k.some((e) => e.st === 0x9e) && k.some((e) => e.st === 0x8e), "a key on the Play page: told, down and up");
process.exit(fails ? 1 : 0);
