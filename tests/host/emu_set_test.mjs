// SPDX-License-Identifier: GPL-3.0-only
// The browser build in Node: each song its own Mode (format 49), as on the FM-1. A ready-made set loaded as the page
// loads one; on the Set page the first song made Endless, the second Song, the rest left on Set. Then played: Endless
// goes on to the next song once its outro is called (HOME held + PLAY), Song stops at its end.
//   node tests/host/emu_set_test.mjs build/emu/amb.wasm [picture.ppm]
import fs from "fs";
const wasm = fs.readFileSync(process.argv[2]);
let mem;
const wasi = new Proxy({ clock_time_get: (id, p, out) => { new DataView(mem.buffer).setBigUint64(out, 0n, true); return 0; },
  fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; } }, { get: (t, k) => k in t ? t[k] : () => 0 });
const { instance } = await WebAssembly.instantiate(wasm, { wasi_snapshot_preview1: wasi, env: new Proxy({}, { get: () => () => 0 }) });
const ex = instance.exports; mem = ex.memory;
if (ex._initialize) ex._initialize();
let fails = 0;
const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
const BTN = { GLO: 5, HOME: 6, PLAY: 10 }, ENC = { PRESET: 2, K1: 3 };   // (amb_host.c's BTN_N, ENC_N)
const wait = (ms) => { for (let i = 0; i < ms * 44.1 / 128; i++) ex.web_render(128); };
const down = (...b) => { ex.web_buttons(b.reduce((m, n) => m | 1 << BTN[n], 0)); wait(100); };
const tap = (b) => { down(b); down(); wait(200); };
const turn = (e, n) => { for (let i = 0; i < Math.abs(n); i++) { ex.web_enc(ENC[e], Math.sign(n)); wait(150); } wait(300); };
const piece = () => ex.web_peek(5), playing = () => ex.web_peek(2);
const until = (f, s) => { for (let i = 0; i < s * 4 && !f(); i++) wait(250); return !!f(); };
const outro = () => { down("HOME"); down("HOME", "PLAY"); down("HOME"); down(); };
const row = (k) => { const fb = new Uint16Array(mem.buffer, ex.web_fb(), 240 * 240); return fb.slice((46 + k * 15) * 240, (60 + k * 15) * 240).filter((v, i) => i % 240 >= 150 && i % 240 < 200).join(); };   // (ui.c SL_*: a row's Mode)

const shot = (file) => {
  const fb = new Uint16Array(mem.buffer, ex.web_fb(), 240 * 240), o = Buffer.alloc(240 * 240 * 3);
  fb.forEach((b, i) => { const v = b >> 8 | (b & 255) << 8; o[i * 3] = (v >> 11) * 255 / 31; o[i * 3 + 1] = (v >> 5 & 63) * 255 / 63; o[i * 3 + 2] = (v & 31) * 255 / 31; });
  fs.writeFileSync(file, Buffer.concat([Buffer.from("P6 240 240 255\n"), o]));
};

ex.web_master(2800); ex.web_boot(); wait(500);
const set = fs.readFileSync("sets/hauptraum.bln1");
new Uint8Array(mem.buffer, ex.web_set_buf(), set.length).set(set);
check(ex.web_set_load(set.length) >= 0, "Hauptraum loaded, as the page loads a set");
wait(3000);
if (playing()) tap("PLAY");
wait(500);
const first = piece();
tap("GLO"); tap("GLO"); wait(1500);
const before = [0, 1, 2, 3].map(row); if (process.argv[3]) shot(process.argv[3] + '.before');
turn("K1", -2);                                    // Endless
turn("PRESET", 1); wait(500);
check(piece() === first + 1, "PRESETS picks the second song");
turn("K1", -1);                                    // Set to Song
turn("PRESET", -1); wait(2000);
const after = [0, 1, 2, 3].map(row);
check(after[0] !== before[0] && after[1] !== before[1], "the first two rows show their new Modes");
check(after[2] === before[2] && after[3] === before[3], "the other songs keep theirs");
if (process.argv[3]) shot(process.argv[3]);
tap("PLAY"); wait(4000);
check(playing() && piece() === first, "PLAY: the Endless song plays");
outro();
check(until(() => piece() === first + 1, 150), "its outro called: on to the next song");
wait(20000);
check(playing() && piece() === first + 1, "the next song plays");
outro();
check(until(() => !playing(), 150) && piece() === first + 1, "a Song: it stops at its end");
wait(10000);
check(!playing() && piece() === first + 1, "and nothing follows it");
console.log(fails ? `emu_set: ${fails} FAILED` : "emu_set: all ok");
process.exit(fails ? 1 : 0);
