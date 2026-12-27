// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, Ugo 2026-12-27: "in dongle mode the device shall not play its own music or change its state at all") the FM-1 as
// BLN Web Studio's controls: DONGLE (setwire.c, ui.c's dongle) from the simulator. Every button, knob and key is told and does
// nothing there; it is silent; its lights and screen are the Studio's; afterwards it is as it was.
//   node tests/host/studio_dongle_test.mjs [SHOTDIR]
import fs from "fs";
import os from "os";
import path from "path";
import { HostLink, HOST } from "./hostlink.mjs";
import * as X from "../../web/bln1sets.js";
import * as N from "../../web/studio_panel.js";
import * as M from "../../web/studio_model.js";

let fails = 0;
const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
if (!fs.existsSync(HOST)) { console.log("no build/host/amb_host: run host/build_host.sh"); process.exit(1); }
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-dongle-"));
const link = new HostLink("wait 600\n", tmp);
await link.ready;
let seq = 0;
async function ask(cmd, body, same = false) {
  link.drain();
  link.send(X.sxFrame(cmd, same ? seq : ++seq, body));
  for (let i = 0; i < 20; i++) { const f = X.sxParse(await link.read(2000)); if (f && f.seq === (seq & 0x7f)) return f; }
  return null;
}
// (a line is echoed as it starts: the next one's echo says it is done)
async function expect(what, v) { const n = link.log.length; await link.cmd(`expect ${what} ${v}`); await link.cmd("wait 1"); return !link.log.slice(n).some((l) => /FAIL/.test(l)); }
async function dump(name) { const f = path.join(tmp, name); await link.cmd(`pardump ${f}`); await link.cmd("wait 1"); return fs.readFileSync(f, "utf8"); }

const set = M.openSet(new Uint8Array(fs.readFileSync("sets/hauptraum.bln1")));
const u = { page: "Chord", strip: "", step: -1, lane: 0, slot: 0, bar: 0 }, c = { set, p: set.pieces[0], v: N.liveDefaults(), u };
const body = () => N.dongleAsk(c, { btn: 1 << 11 | 1 << 2, keys: 0x4000041, said: "Cutoff 62" });
const dongle = async () => N.readDongle((await ask(0x42, body())).body);
const got = { ev: [], enc: Array(7).fill(0) };
const take = async () => { const d = await dongle(); got.ev.push(...d.events); d.enc.forEach((n, i) => { got.enc[i] += n; }); got.last = d; return d; };
const run = async (...l) => { for (const x of l) { await link.cmd(x); await take(); } };

check(!(await expect("view", 99)), "(the simulator says what is not so)");
check(((await ask(X.HELLO, [])).body[15] & 24) === 16, "HELLO says DONGLE");
// a BLN-1 at work: playing, on a page of its own, a mute, the echo held, something not saved
if (await expect("playing", 0)) await link.cmd("tap PLAY");
for (const l of ["tap SEL", "tapkey w0", "tap HOME", "tap ARP", "turn K1 5", "tap REC", "wait 1500"]) await link.cmd(l);
const states = { view: 2, mutes: 1, frozen: 1, dirty: 1, piece: 0 };
for (const [k, v] of Object.entries(states)) check(await expect(k, v), `before: ${k} ${v}`);
check(await expect("playing", 1), "before: playing");
const before = await dump("before");

let d = await dongle();
check(d && !d.events.length && !d.enc.some(Boolean), "the first answer: nothing from before");
await link.cmd("wait 300"); await dongle();
check(await expect("playing", 0), "taken over: stopped");
await link.cmd("peakreset"); await link.cmd("wait 500"); await dongle();
check(await expect("peak_db_max", -120), "silent, the held echo too");

const all = Object.keys(N.BUTTONS).concat("PLAY", "REC", "OCT-", "OCT+");
for (const b of all) await run(`tap ${b}`);
check(all.every((b) => [true, false].every((dn) => got.ev.some((e) => e.btn === b && e.down === dn))), "every button told, down and up");
got.ev.length = 0;
for (let k = 0; k < 27; k++) await run(`tapkey ${k}`);
check(got.ev.length === 54 && [...Array(27).keys()].every((k) => got.ev[2 * k].key === k && got.ev[2 * k].down && !got.ev[2 * k + 1].down), "every key told, down and up");
for (const e of ["SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"]) await run(`turn ${e} 5`, `turn ${e} -2`);
check(got.enc.every((n) => n === 3), `every knob's clicks told (${got.enc})`);
await run("press GLO", "wait 1500", "wait 1500", "wait 1500", "release GLO", "press EDIT", "wait 1800", "release EDIT", "press HOME", "wait 1800", "turn PRESET 2", "release HOME");
await run("midi 90 3c 64", "midi b0 4a 10", "midi fa 0 0", "master 4096", "wait 300");
check(got.last.master === 64, "MASTER told");
await run("key 5 down"); check(got.last.keys === 32, "a key held: down in the state"); await run("key 5 up");
for (let i = 0; i < 4; i++) await run("wait 1500");      // (longer than autosave waits)
check(await expect("playing", 0), "PLAY, MIDI's start: still stopped");
if (process.argv[2]) { fs.mkdirSync(process.argv[2], { recursive: true }); await link.cmd("shot fm1-dongle.png"); await link.cmd("wait 1"); await dongle(); fs.copyFileSync(path.join(tmp, "fm1-dongle.png"), path.join(process.argv[2], "fm1-dongle.png")); }
// an answer lost
await link.cmd("turn K2 4"); await link.cmd("wait 40");
const a = await ask(0x42, body()), b = await ask(0x42, body(), true);
check(N.readDongle(a.body).enc[4] === 4 && Buffer.from(a.body).equals(Buffer.from(b.body)), "an answer lost, asked again: the same one");
check((await dongle()).enc[4] === 0, "and once");

// let go of, a key still down: it does nothing here; then the FM-1 is itself, as it was
await link.cmd("key w0 down"); await ask(0x42, [0]); await link.cmd("wait 200"); await link.cmd("key w0 up"); await link.cmd("wait 100");
for (const [k, v] of Object.entries(states)) check(await expect(k, v), `after: ${k} ${v}`);
check(await expect("playing", 0), "after: stopped, till PLAY");
const after = (await dump("after")).split(/\s+/), differ = before.split(/\s+/).map((x, i) => [x, after[i]]).filter(([x, y]) => x !== y);
check(!differ.length, `after: every value as it was${differ.length ? ": " + differ.join("; ") : ""}`);
await link.cmd("tap PLAY"); await link.cmd("wait 100"); check(await expect("playing", 1), "PLAY is its own again");
await dongle(); await link.cmd("wait 2500"); check(await expect("playing", 0), "asked again: taken over");
await link.cmd("wait 1000"); await link.cmd("tap ENV"); await link.cmd("wait 100"); check(await expect("view", 1), "unasked for 3 s: itself again");

await link.close();
fs.rmSync(tmp, { recursive: true, force: true });
console.log(fails ? `studio_dongle: ${fails} failed` : "studio_dongle: all ok");
process.exit(fails ? 1 : 0);
