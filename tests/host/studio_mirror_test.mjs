// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, Ugo 2026-12-27) the FM-1 mirrored in BLN Web Studio: MIRROR (setwire.c, ui.c's sxw_mirror) from the simulator, read
// by web/studio_panel.js. Every button's page, every knob's value, the keys, the presses; what the Studio itself sent
// (PARAM) not told back; a lost answer told again; nothing from before the first one.
//   node tests/host/studio_mirror_test.mjs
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

// ui.c's own tables
const ui = fs.readFileSync("firmware/src/app/ui.c", "utf8").replace(/\/\*[\s\S]*?\*\//g, "");
const names = [...ui.match(/VIEW_NAME\[NVIEWS\] = \{([^}]*)\}/)[1].matchAll(/"([^"]*)"/g)].map((m) => m[1]);
check(JSON.stringify(names) === JSON.stringify(N.VIEWS), "VIEWS: ui.c's pages, in its order");
const live = [...ui.match(/LIVE\[6\] = \{([^}]*)\}/)[1].matchAll(/K_\w+/g), ...ui.match(/K_PAGES,\s*(K_SYVOICE[^}]*)\}/)[1].matchAll(/K_\w+/g)].map((m) => m[0]);
const IDS = { K_ENERGY: "energy", K_DUB: "wet", K_DRIVE: "drive", K_EQLO: "eqlo", K_EQMID: "eqmid", K_EQHI: "eqhi", K_SYVOICE: "voice", K_SYCUT: "cut", K_SYRES: "res", K_SYDRIVE: "sdrive", K_SYCRUSH: "crush",
  K_SYLEVEL: "level", K_SYSYNC: "sync", K_SYLOOP: "loop", K_SYFILT: "filt", K_SYENV: "env", K_SYATT: "att", K_SYDEC: "dec", K_SYSUS: "sus", K_SYREL: "rel" };
check(JSON.stringify(live.map((k) => IDS[k])) === JSON.stringify(N.MIRROR_LIVE), "MIRROR_LIVE: the playing knobs, in the firmware's order");

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-mirror-"));
const link = new HostLink("wait 600\n", tmp);
await link.ready;
let seq = 0;
async function ask(cmd, body, same = false) {
  link.drain();
  link.send(X.sxFrame(cmd, same ? seq : ++seq, body));
  for (let i = 0; i < 20; i++) { const f = X.sxParse(await link.read(2000)); if (f && f.seq === (seq & 0x7f)) return f; }
  return null;
}
const mirror = async () => N.readMirror((await ask(0x42, [1])).body);
// a script's lines, asked in between (the values and events of all the answers together, the state as it is after)
async function after(...lines) {
  const ev = [], val = [];
  let m;
  const take = async () => { m = await mirror(); ev.push(...m.events); val.push(...m.values); };
  for (const l of lines) { await link.cmd(l); await take(); }
  await link.cmd("wait 60"); await take();
  return { ...m, events: ev, values: val };
}
const setBytes = new Uint8Array(fs.readFileSync("sets/hauptraum.bln1"));
const set = M.openSet(setBytes), c = { set, p: set.pieces[0], v: N.liveDefaults(), u: {} };

const hello = await ask(X.HELLO, []);
check(hello && (hello.body[15] & 8), "HELLO says MIRROR (byte 15 bit 3)");
await link.cmd("tap ENV"); await link.cmd("turn K1 5"); await link.cmd("wait 100");
let m = await mirror();
check(m && !m.events.length && !m.values.length && N.VIEWS[m.view] === "Chord", "the first answer: where it stands, nothing from before");

// every page button, through all its pages
await link.cmd("tap GLO"); await link.cmd("tap GLO"); await after("turn K3 1");
for (const [b, d] of Object.entries(N.BUTTONS)) {
  const seen = [];
  await after(b === "HOME" ? "tap FX" : "tap HOME");
  for (let i = 0; i < d.pages.length; i++) { m = await after(`tap ${b}`); seen.push((N.mirrorPlace(m) || {}).page); }
  check(JSON.stringify(seen) === JSON.stringify(d.pages) && m.events.some((e) => e.btn === b && e.down) && m.events.some((e) => e.btn === b && !e.down), `${b}: ${seen.join(", ")}`);
}

// every knob on every page: its value told as it stands
{
  let turned = 0; const silent = [];
  for (const [b, d] of Object.entries(N.BUTTONS)) {
    await after(b === "HOME" ? "tap FX" : "tap HOME");
    for (const page of d.pages) {
      await after(`tap ${b}`);
      for (const [k, enc] of ["K1", "K2", "K3", "K4", "ALGO", "SELECT"].entries()) {
        const name = k < 4 ? N.LABELS[page][k] : enc;
        if (!name || ["Store", "Load", "Slot", "Lane"].includes(name)) continue;
        let got = [];
        for (const n of [6, -9]) if (!got.length) { m = await after(`turn ${enc} ${n} 40`); got = m.values; }
        turned++;
        if (!got.length) { silent.push(`${page} ${name}`); continue; }
        for (const [i, v] of got) {
          const to = N.mirrorValue(c, i, v);
          if (!to || (i < 0x4000 && c.p.par[i] !== v)) silent.push(`${page} ${name}: ${i} = ${v} not taken`);
        }
      }
    }
  }
  // FM pages on a voice that isn't FM, the glide pages in Endless: the FM-1's own knobs rest there
  const rest = silent.filter((s) => !/ FM | glide /.test(s));
  check(!rest.length, `every knob told and taken (${turned} turned${rest.length ? "; not: " + rest.join("; ") : ""})`);
  if (silent.length) console.log("       resting on the FM-1 too: " + silent.join(", "));
}

// the slot, the lane; keys: the scale, a step, a chord's root, the desk, the synth
await after("tap HOME", "tap EDIT");
m = await after("turn K1 2 60"); check(m.slot > 0 && m.view === N.VIEWS.indexOf("Chords"), `the Chords slot (${m.slot + 1})`);
m = await after("tapkey 3"); check(m.values.length > 0 && m.events.filter((e) => e.key === 3).length === 2, "a key on Chords: the slot's root, the press and the release");
await after("tap FX");
m = await after("tapkey 4"); check(m.values.some(([i]) => i === 0x4100), "a key elsewhere: the scale");
await after("tap SEQ", "tap SEQ", "tap SEQ", "tap SEQ");
m = await after("turn K1 1"); check(N.mirrorPlace(m).page === "Pattern" && m.lane === 1, "the Pattern page's lane");
m = await after("tapkey w5"); check(m.values.some(([i]) => /^Shaker steps/.test(M.T.params[i]?.name || "")), "a white key there: the lane's steps");
await link.cmd("key w2 down"); m = await after("wait 400"); check(N.mirrorPlace(m).step === 2, "held: the step's own knobs"); await after("key w2 up");
await after("tap SEL");
m = await after("tapkey w0"); check(m.mutes === 1, "the desk: the chord muted"); await after("tapkey w0");
await link.cmd("key w3 down"); m = await after("wait 400"); check(N.mirrorPlace(m).strip === "Bass strip", "the bass key held: its strip");
m = await after("turn K1 3 40"); check(m.values.some(([i]) => i === M.PAR.BASS), "its Level turned"); await after("key w3 up");
await link.cmd("key w9 down"); m = await after("wait 50"); check(m.moves === 2, "Open held: the move"); m = await after("key w9 up"); check(m.moves === 0, "let go");
await link.cmd("key b9 down"); m = await after("wait 400"); check(N.mirrorPlace(m).strip === "U2", "U2 held: its knobs"); m = await after("turn K2 3 40"); check(m.values.some(([i]) => i >= 0x8000), "its knob"); await after("key b9 up");
m = await after("tap OCT+"); check(m.values.some(([i]) => i === M.PAR.TEMPO), "OCT+: the tempo");
m = await after("tap REC"); check(m.flags & 4, "REC: dub hold"); await after("tap REC");
const played = m.playing; m = await after("tap PLAY"); check(m.playing !== played, "PLAY"); 
const was = m.piece; m = await after("turn PRESET 1"); if (m.playing) { await after("tap PLAY"); m = await after("turn PRESET 1"); } check(m.piece !== was, "PRESETS: the song");
await after("press GLO", "wait 700"); m = await after("release GLO"); check(m.events.some((e) => e.did === "saved"), "GLO held: saved");
await after("wait 1500");

// what the Studio sends isn't told back; the same request again: the same answer
await ask(0x41, [1, 32, 0, 40, 0]); m = await after("wait 60"); check(!m.values.length, "a value sent by the Studio (PARAM) is not told back");
await link.cmd("tap FX"); await link.cmd("turn K1 3 40"); await link.cmd("wait 40");
const a = await ask(0x42, [1]), b = await ask(0x42, [1], true);
check(N.readMirror(a.body).values.length > 0 && Buffer.from(a.body).equals(Buffer.from(b.body)), "an answer lost, asked again: the same one");
check(!(await mirror()).values.length, "and once");
await ask(0x42, [0]); await link.cmd("turn K1 3 40"); m = await mirror(); check(!m.values.length, "off, then on: anew");

link.close();
fs.rmSync(tmp, { recursive: true, force: true });
if (fails) { console.log(`studio_mirror: ${fails} failed`); process.exit(1); }
console.log("studio_mirror: all ok");
process.exit(0);
