// SPDX-License-Identifier: GPL-3.0-only
// The browser build in Node: the Play synth's recording handed out once recorded, and put back (BLN Studio keeps it with
// its song). Recorded with REC on the Play page, read, another put in its place, emptied, and the first put back: the
// same notes on the same steps, in time with the song, in a BLN-1 just started too.
//   node tests/host/emu_syn_test.mjs build/emu/amb.wasm
import fs from "fs";
const wasm = fs.readFileSync(process.argv[2]);
let fails = 0;
const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
const PLAY = 1 << 10, REC = 1 << 11, V_SYNTH = 36, HEAD = 16, LOOP = 4 - 1;
async function bln() {
  let mem;
  const wasi = new Proxy({ clock_time_get: (id, p, out) => { new DataView(mem.buffer).setBigUint64(out, 0n, true); return 0; },
    fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; } }, { get: (t, k) => k in t ? t[k] : () => 0 });
  const { instance } = await WebAssembly.instantiate(wasm, { wasi_snapshot_preview1: wasi, env: new Proxy({}, { get: () => () => 0 }) });
  const ex = instance.exports; mem = ex.memory;
  if (ex._initialize) ex._initialize();
  ex.web_master(2800); ex.web_boot();
  const wait = (ms) => { for (let i = 0; i < ms * 44.1 / 128; i++) ex.web_render(128); };
  const tap = (b) => { ex.web_buttons(b); wait(100); ex.web_buttons(0); wait(100); };
  const until = (f, s) => { for (let i = 0; i < s * 100 && !f(); i++) wait(10); return !!f(); };
  const put = (id, b, knobs = 1) => { new Uint8Array(mem.buffer, ex.web_syn_buf(), b.length).set(b); ex.web_syn_put(id, b[1], knobs); };
  const get = () => { const n = ex.web_syn(); return n ? new Uint8Array(mem.buffer, ex.web_syn_buf(), n).slice() : null; };
  wait(500);
  const set = fs.readFileSync("sets/hauptraum.bln1");
  new Uint8Array(mem.buffer, ex.web_set_buf(), set.length).set(set);
  ex.web_set_load(set.length); wait(1000);
  if (ex.web_peek(2)) tap(PLAY);
  return { ex, wait, tap, until, put, get, step: () => ex.web_peek(8), state: () => ex.web_peek(9), bars: () => ex.web_peek(0) };
}
const events = (b) => Array.from({ length: b[1] }, (_, i) => `${b[HEAD + 2 * i]}:${b[HEAD + 2 * i + 1]}`).sort().join(" ");

const a = await bln();
a.get();
check(a.get() === null, "nothing changed: nothing said");
a.ex.web_page(V_SYNTH, 0, 0); a.wait(100);
a.tap(PLAY); a.tap(REC);
check(a.until(() => a.state() === 2, 10), "REC: it records from the next bar");
a.until(() => a.bars() % 16 === 4, 4);
a.ex.web_keys(1 << 0 | 1 << 7); a.wait(300); a.ex.web_keys(0);
check(a.get() === null, "while it records, nothing is said");
check(a.until(() => a.state() === LOOP, 12), "two bars on, it loops");
const mine = a.get();
check(mine && mine[1] === 4 && mine[0] === 0, `its two notes are said, on and off (${mine && events(mine)})`);

const other = new Uint8Array(HEAD + 4); other.set(mine.subarray(0, HEAD)); other.set([7, 2]); other[2 + 1] = 90; other.set([0, 60, 4, 60 | 0x80], HEAD);
a.put(7, other);
check(a.get() === null, "another put in: not said back");
a.wait(3000);
check(a.get() === null && a.state() === LOOP, "it loops, unchanged");
a.put(8, new Uint8Array(HEAD), 0);
check(a.state() === 0 && a.get() === null, "none put in: empty");
a.put(9, mine); a.wait(200);
const len = 16 << mine[2 + 7];
let same = 0, n = 0;
for (let i = 0; i < 200; i++) { a.wait(23); n++; if (a.step() === (a.bars() - 1) % len) same++; }
check(same === n, `put back while the song plays: in time with it (${same} of ${n})`);
a.ex.web_buttons(REC); a.wait(1500); a.ex.web_buttons(0); a.wait(100);
const gone = a.get();
check(gone && gone[0] === 9 && gone[1] === 0, "REC held: cleared, and that is said, with its id");

const b = await bln();
b.put(1, mine); b.wait(500);
check(b.state() === LOOP && b.get() === null, "in a BLN-1 just started, off the Play page: there");
b.tap(PLAY); b.wait(1000);
check(b.step() === b.bars() - 1, "PLAY: from its first step");
b.put(2, b.get() || mine); b.ex.web_syn_put(2, 0, 0); b.wait(50);
b.put(3, mine);
b.ex.web_page(V_SYNTH, 0, 0); b.wait(100); b.ex.web_enc(4, 1); b.wait(200);
const back = b.get();
check(back && events(back) === events(mine) && back[2 + 1] === mine[2 + 1] + 1, "a knob turned: said, with the same notes");
process.exit(fails ? 1 : 0);
