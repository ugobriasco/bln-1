// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, Ugo 2026-12-28: "in dongle mode I would like to see the wave graph and the bars timeline of the SEL screen") the
// FM-1's screen while it is the Studio's controls: the browser build plays, what web_show says of it goes to a simulated
// FM-1 with DONGLE, which draws it; without it, or with the Studio stopped, the splash.
//   node tests/host/studio_show_test.mjs build/emu/amb.wasm [SHOTDIR]
import fs from "fs";
import os from "os";
import path from "path";
import { HostLink, HOST } from "./hostlink.mjs";
import * as X from "../../web/bln1sets.js";
import * as N from "../../web/studio_panel.js";

let fails = 0;
const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
if (!fs.existsSync(HOST)) { console.log("no build/host/amb_host: run host/build_host.sh"); process.exit(1); }
// the browser's BLN-1
let mem;
const wasi = new Proxy({ clock_time_get: (id, p, out) => { new DataView(mem.buffer).setBigUint64(out, 0n, true); return 0; },
  fd_write: (fd, iov, n, out) => { new DataView(mem.buffer).setUint32(out, 0, true); return 0; } }, { get: (t, k) => k in t ? t[k] : () => 0 });
const { instance } = await WebAssembly.instantiate(fs.readFileSync(process.argv[2]), { wasi_snapshot_preview1: wasi, env: new Proxy({}, { get: () => () => 0 }) });
const ex = instance.exports; mem = ex.memory;
if (ex._initialize) ex._initialize();
ex.web_master(2800); ex.web_boot();
const set = fs.readFileSync(new URL("../../sets/hauptraum.bln1", import.meta.url));   // (its pieces are songs)
new Uint8Array(mem.buffer, ex.web_set_buf(), set.length).set(set);
check(ex.web_set_load(set.length) >= 0, "a set of songs loaded");
const render = (s) => { for (let i = 0; i < s * 44100 / 128; i++) ex.web_render(128); };
const show = () => { const n = ex.web_show(); return [...new Uint8Array(mem.buffer, ex.web_mir_buf(), n)]; };
const PLAY = 1 << 10, tap = (b) => { ex.web_buttons(b); render(0.1); ex.web_buttons(0); render(0.1); };
// the FM-1
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-show-"));
const link = new HostLink("wait 600\n", tmp);
await link.ready;
let seq = 0;
async function dongle(more) {
  link.drain(); link.send(X.sxFrame(0x42, ++seq, [...N.dongleAsk(), ...more]));
  for (let i = 0; i < 20; i++) { const f = X.sxParse(await link.read(2000)); if (f && f.seq === (seq & 0x7f)) return f; }
  return null;
}
const shot = async (name) => { await link.cmd(`shot ${name}.png`); await link.cmd("wait 1"); return fs.readFileSync(path.join(tmp, `${name}.png`)); };
const screen = async (name, more) => { for (let i = 0; i < 5; i++) { await dongle(more); await link.cmd("wait 400"); } return shot(name); };

render(0.5); if (show()[0] & 8) tap(PLAY);   // (it starts by itself)
const still = show();
check(still.length === 61 && !(still[0] & 8) && still.slice(43).every((v) => !v), "stopped: it says so, no spectrum");
const splash = await screen("fm1-stopped", still);
check(splash.equals(await screen("fm1-old", [])), "stopped, or an older Studio: the splash");
await link.cmd("splash 25"); check(splash.equals(await shot("splash")), "(it is the splash)");
if (!(show()[0] & 8)) tap(PLAY);
render(6);
const a = show();
check(!!(a[0] & 8) && a.slice(43).some((v) => v > 60), "playing: a spectrum");
check(a.slice(14, 43).some((v) => v > 1), "and the bars to come");
const s1 = await screen("fm1-playing", a);
check(!s1.equals(splash), "the FM-1 draws it");
render(24);
const b = show(), s2 = await screen("fm1-later", b);
check((b[6] | b[7] << 8) > (a[6] | a[7] << 8) && !s2.equals(s1), "later: other bars, another picture");
tap(1 << 1); ex.web_keys(1 << 13); render(0.1); ex.web_keys(0);   // (SEL, a scene: a break, then its drop)
let word = 0; for (let i = 0; i < 60 && !word; i++) { render(0.5); const c = show(); if (c[1] >> 4 && (c[4] | c[5] << 8) === 1) word = c; }
check(!!word, "a change in the next bar"); if (word) await screen("fm1-change", word);
// bytes that make no sense do no harm
for (let i = 0; i < 20; i++) await dongle([15, ...Array.from({ length: 60 }, () => Math.random() * 256 | 0)]);
await link.cmd("wait 200"); check(!!(await dongle(b)), "odd bytes: still there");
check(splash.equals(await screen("fm1-again", still)), "stopped again: the splash");
if (process.argv[3]) { fs.mkdirSync(process.argv[3], { recursive: true }); for (const f of fs.readdirSync(tmp)) if (/^fm1-.*png$/.test(f)) fs.copyFileSync(path.join(tmp, f), path.join(process.argv[3], f)); }
await link.close();
fs.rmSync(tmp, { recursive: true, force: true });
console.log(fails ? `studio_show: ${fails} failed` : "studio_show: all ok");
process.exit(fails ? 1 : 0);
