// SPDX-License-Identifier: GPL-3.0-only
// BLN Web Studio's model (web/studio_model.js) in Node, checked against the firmware (the host simulator):
//  - every ready-made set opens (lifted to today's format), saves and reads back the same, its sound untouched;
//  - the drum pattern written: steps, accents, bars (a bar never written takes the one it repeats), a lane's sound,
//    a step written on Auto plays 1 bar from a plain start; the simulator loads the set and has the very values;
//  - the seed's profiles set Play, the walk, Change, Vary, Motion, Drift as the firmware reads them;
//  - the sirens' knobs, kept in range; names the FM-1 takes; storage: frames, a set too big refused;
//  - an older BLN-1's format (46): written cut short, 4 bars played as 1, read by the codec;
//  - copying a sound copies its values and nothing else.
//   node tests/host/studio_test.mjs     (from the repo root; needs build/host/amb_host_bln: host/build_host.sh)
import { execFileSync } from "child_process";
import fs from "fs";
import path from "path";
import * as M from "../../web/studio_model.js";
import { parse } from "../../web/bln1container.js";
import { P_SMODE } from "../../web/bln1makeset.js";

const HOST = "build/host/amb_host_bln";
let failed = 0;
const ok = (c, what) => { console.log(`${what.padEnd(76)} ${c ? "ok" : "FAIL"}`); if (!c) failed++; };
const throws = (fn, code) => { try { fn(); return false; } catch (e) { return e.code === code; } };

// home patterns (amb.c's masks and en_euclid), no simulator
{
  const blank = () => ({ par: new Array(M.NPAR).fill(0) });
  const attacks = (cells) => cells.map((c) => c.attack ? 1 : 0).join("");
  const drone = blank();
  const d = M.bassHome(drone, 0);
  ok(attacks(d.cells) === "1000000000000000" && d.cells.slice(1, 15).every((c) => c.tie) && !d.cells[15].tie && d.bars === 1,
    "Drone: the downbeat, held through the bar");
  const off = blank(); off.par[M.PAR.GROOVE] = 1;
  const o = M.bassHome(off, 0);
  ok(attacks(o.cells) === "0010001000100010" && o.cells[3].tie && o.cells[15].tie && o.cells.every((c) => !c.attack || c.semi === 0),
    "Offbeat: 0x4444, each note held, on the root");
  const sync = blank(); sync.par[M.PAR.GROOVE] = 3;
  ok(attacks(M.bassHome(sync, 0).cells) === "1000000100100000", "Sync: the engine's pattern (0x0481), not the knob's index");
  const nile = blank(); nile.par[M.PAR.GROOVE] = 7; nile.par[M.PAR.MODE] = 5;
  const n0 = M.bassHome(nile, 0), n1 = M.bassHome(nile, 1);
  ok(n0.bars === 2 && n0.cells.filter((c) => c.attack).map((c) => c.semi).join() === "0,3,3" &&
     n1.cells.filter((c) => c.attack).map((c) => c.semi).join() === "0,-5,-5",
    "Nile, minor: bar 1 root and two thirds, bar 2 root and two fifths down");
  const stabs = blank();
  stabs.par[M.PAR.STABS] = 3; const s3 = M.chordStabs(stabs);
  stabs.par[M.PAR.STABS] = 9;
  ok(s3 === 0x1084 && M.chordStabs(stabs) === 0x1010, "stabs: 3 is Euclidean 0x1084, Skank is 0x1010");
  stabs.par[M.PAR.STABS] = 7;
  ok(M.chordStabs(stabs) === 0x1144, "Quadrant figure: 0x1144");
  const nz = blank();
  ok(M.noiseHome(nz).hits === 0 && M.noiseHome(nz).pat === 0, "noise density 0: no hits");
  nz.par[M.PAR.NOISE_DENSITY] = 50;
  const n50 = M.noiseHome(nz);
  ok(n50.hits === 8 && n50.pat === 0x11111111, "noise density 50: eight hits across two bars");
}
if (failed) { console.log(`${failed} failed`); process.exit(1); }
if (!fs.existsSync(HOST)) { console.log(`no ${HOST}: run host/build_host.sh`); process.exit(1); }
const tmp = fs.mkdtempSync("build/host/st-");
const host = (script) => { const f = path.join(tmp, "s.amb"); fs.writeFileSync(f, script); return execFileSync(HOST, [f, tmp], { encoding: "latin1", maxBuffer: 1 << 26 }); };
const put = (name, b) => { const f = path.join(tmp, name); fs.writeFileSync(f, b); return f; };

// ---------------------------------------------------------------------------------------------------- open, save
const ready = JSON.parse(fs.readFileSync("sets/sets.json", "utf8"));
for (const o of ready) {
  const b = new Uint8Array(fs.readFileSync("sets/" + o.file));
  const s = M.openSet(b), out = M.saveSet(s), s2 = M.openSet(out);
  const lifted = (par, n) => par.length === M.NPAR && par.slice(n).every((v) => v === 0);
  const orig = parse(b).chunks.filter((c) => c.id === "PIEC");
  const mode = parse(b).header.format < 49 ? parse(b).chunks.find((c) => c.id === "GLOB").par[P_SMODE] : -1;   // (format 49: each piece's own; before, one for all)
  ok(s.pieces.length === o.pieces.length && s.pieces.every((p, k) => p.name === o.pieces[k] && lifted(p.par, orig[k].par.length) &&
     orig[k].par.every((v, i) => (i === P_SMODE && mode >= 0 ? mode : v) === p.par[i])) && s2.pieces.every((p, k) => p.par.join() === s.pieces[k].par.join()) &&
     parse(out).header.format === M.FORMAT, `${o.name}: opens (today's format), saves, reads back the same`);
}
ok(throws(() => M.openSet(new Uint8Array(64)), "file"), "not a .bln1: refused");

// ---------------------------------------------------------------------------------------------------- the drums
const base = new Uint8Array(fs.readFileSync("sets/hauptraum.bln1"));
const s = M.openSet(base), p = s.pieces[0];
ok(M.drumBars(p) === 0, "Klettern's drums: Auto");
M.setStep(p, 3, 0, 5, 2);
ok(M.drumBars(p) === 1 && M.stepState(p, 0, 0, 0) === 1 && M.stepState(p, 0, 0, 4) === 1 && M.stepState(p, 3, 0, 5) === 2 &&
   M.stepState(p, 3, 0, 6) === 0, "a step written on Auto: 1 bar, a plain start (the kick on the four), the step accented");
M.setDrumBars(p, 4);
ok(M.stepState(p, 0, 3, 8) === 1 && M.stepState(p, 3, 2, 5) === 2, "4 bars: bars 2-4 take bar 1's steps");
M.setStep(p, 0, 3, 15, 1); M.setStep(p, 0, 3, 0, 0); M.setStep(p, 1, 2, 15, 1);
M.setLaneSound(p, 4, 5);
ok(M.stepState(p, 0, 3, 15) === 1 && M.stepState(p, 0, 3, 0) === 0 && M.stepState(p, 0, 0, 0) === 1 && M.laneSound(p, 4) === 5 &&
   M.laneSound(p, 3) === 0, "bar 4 changed alone; the clap's own sound Dusty, the rim's the kit's");
ok(throws(() => M.setDrumBars(p, 3), "bars") && throws(() => M.setLaneSound(p, 0, 6), "sound"), "3 bars, a 7th sound: refused");

// ---------------------------------------------------------------------------------------------------- the seed
M.applyProfile(p, 0);
ok(M.profileOf(p) === 0 && M.chordPlay(p) === "Walk" && M.walk(p) === "Prog" && p.par[M.PAR.PLAY] === 3, "Smooth walk: Walk, Prog (Play 3)");
M.applyProfile(p, 1);
ok(M.profileOf(p) === 1 && M.chordPlay(p) === "Hold" && p.par[M.PAR.PLAY] === (M.PHOLD | M.PLOOP | 3), "Locked: Hold (Play 15)");
M.setChordPlay(p, "Walk", "Wander");
ok(p.par[M.PAR.PLAY] === 1 && M.profileOf(p) === -1, "Walk, Wander by hand: Play 1, no profile");
M.applyProfile(p, 0);
ok(M.setPar(p, M.PAR.TEMPO, 500) === M.info(M.PAR.TEMPO).hi && M.show(M.PAR.ROOT, 5) === "F", "values kept in range; shown as the FM-1 shows them");
M.setPar(p, M.PAR.TEMPO, 133);

// ---------------------------------------------------------------------------------------------------- sirens, names
M.setSirenKnob(s, 1, 0, 999);
ok(M.sirenKnob(s, 1, 0) === M.T.sirens[1].knobs[0].hi && M.sirenKnob(s, 0, 3) === s.glob.sir[3], "a siren's knob kept in range, in GLOB");
M.setSirenKnob(s, 1, 0, 5);
ok(M.fitName("Hauptraum fork!!") === "Hauptraum fo" && M.fitName("@@@") === "Untitled", "names fitted to what the FM-1 takes");
s.name = "Studio Test";

// ---------------------------------------------------------------------------------------------------- the firmware has it
const out = M.saveSet(s);
const f = put("studio.bln1", out);
const w = (lane, bar) => (p.par[[89, 239, 244, 249][bar] + lane] << 16 >> 16);
const log = host(`# (build: BLN)\nsetin ${f}\n` +
  `expect par105 3\nexpect par${M.PAR.TEMPO} 133\nexpect par${M.PAR.PLAY} 3\nexpect par${M.PAR.DRUM_SOUNDS} ${p.par[M.PAR.DRUM_SOUNDS]}\n` +
  `expect par89 ${w(0, 0)}\nexpect par249 ${w(0, 3)}\nexpect par245 ${w(1, 2)}\nexpect par97 ${p.par[97]}\nexpect format 49\n`);
ok(/ok setin/.test(log) && !/FAIL/.test(log), "the simulator loads it as the FM-1 loads a set: the same values");

// ---------------------------------------------------------------------------------------------------- written notes (format 48)
{
  const q = M.openSet(M.saveSet(s)), pc = q.pieces[0];
  ok(!M.written(pc, "Bass"), "no notes written: BLN-1 plays the bass");
  M.setNoteStep(pc, "Bass", 0, M.NOTE_ROOT); M.setNoteStep(pc, "Bass", 9, M.NOTE_ROOT + 3 | M.NOTE_ACC); M.setNoteStep(pc, "Bass", 10, M.NOTE_TIE);
  M.setNoteStep(pc, "Chord", 4, 1);
  const r = M.openSet(M.saveSet(q)).pieces[0];
  ok(M.written(r, "Bass") && M.written(r, "Chord") && !M.written(r, "Pings") && M.noteStep(r, "Bass", 0) === 64 &&
     M.noteStep(r, "Bass", 9) === (67 | 128) && M.noteStep(r, "Bass", 10) === 0x7f && M.noteStep(r, "Bass", 8) === 0 &&
     M.noteStep(r, "Chord", 4) === 1, "notes written: saved and read back, a byte a step");
  ok(r.par[254 + 16 + 4] === ((67 | 128) << 8) - 65536 && r.par[254 + 16 + 5] === 0x7f && r.par[254 + 2] === 1, "where the firmware reads them: P_NOTE0 254, step 2k in word k's low byte");
  ok(M.losses(q, 47).length === 2 && M.losses(q, 48).length === 0, "format 47: the written notes said lost");
  M.clearNotes(r, "Bass");
  ok(!M.written(r, "Bass"), "cleared: BLN-1's bass again");
}

// ---------------------------------------------------------------------------------------------------- an older BLN-1
ok(M.canWrite(46) && !M.canWrite(45) && M.losses(s, 46).length === 1 && M.losses(s, 47).length === 0, "format 46 can be written; 4 bars lost there (said)");
const old = M.saveSet(s, 46), oc = parse(old);
ok(oc.header.format === 46 && oc.chunks.filter((c) => c.id === "PIEC").every((c) => c.par.length === 239) &&
   oc.chunks.find((c) => c.id === "PIEC").par[105] === 1, "format 46: 239 values, Drum play 1 bar");
ok(throws(() => M.saveSet(s, 45), "format"), "format 45: refused (too old)");
const back = M.openSet(old);
ok(M.drumBars(back.pieces[0]) === 1 && M.stepState(back.pieces[0], 0, 0, 0) === 1, "read back: 1 bar, bar 1's steps");

// ---------------------------------------------------------------------------------------------------- storage
const st0 = M.storage(null, { 2: out.length });
ok(st0.frames.length === 17 && st0.frames.filter((x) => x === "new").length === 1 && st0.frames.slice(-2).join() === "prep,prep" &&
   st0.free === 13 && st0.fits, "storage: WORK, the set to send, 2 kept erased, 13 free");
const st1 = M.storage([{ kind: 1, index: 0, length: 5000 }, { kind: 2, index: 0, length: 4000, name: "A" }, { kind: 2, index: 2, length: 15000, name: "B" }], { 2: 3000 });
ok(st1.frames.filter((x) => x === "set").length === 2 && st1.free === 12 && st1.sets[2].incoming === 3000 && st1.advice.length === 1,
   "storage: two stored, one replaced: 12 free");
ok(!M.storage(null, { 0: M.FRAME + 1 }).fits, "storage: more than 16 KB doesn't fit");

// ---------------------------------------------------------------------------------------------------- a fork
const item = M.newItem(base, "ready-made");
const fk = M.fork(item, "Mine");
ok(fk.name === "Mine" && M.openSet(fk.bytes).name === "Mine" && fk.id !== item.id && M.commit(fk, out).versions.length === 1,
   "a fork: its own name and id; a save keeps the version before");

if (failed) { console.log(`${failed} failed`); process.exit(1); }
console.log("studio: all ok");
fs.rmSync(tmp, { recursive: true, force: true });
