// SPDX-License-Identifier: GPL-3.0-only
// BLN Web Studio's panel (web/studio_panel.js) against the firmware's own tables, read from firmware/src/app/ui.c:
//  - each button's pages, their order, the ones only Pages All shows; KNOB 1-4's names on every page and strip;
//  - the MIDI controllers it plays through are CC_MAP's;
//  - on every piece of every ready-made set, each knob of each page takes each of its values, reads it back, names it,
//    and, turned back, leaves the piece as it was (but the Pattern page's Play: it writes a plain start); the set edited so still saves and opens the same;
//  - the keys: the drum steps, the chord slot's root, the scale.
//   node tests/host/studio_panel_test.mjs     (from the repo root; no simulator)
import fs from "fs";
import * as M from "../../web/studio_model.js";
import * as N from "../../web/studio_panel.js";

let failed = 0;
const ok = (c, what) => { console.log(`${what.padEnd(76)} ${c ? "ok" : "FAIL"}`); if (!c) failed++; };
const same = (a, b, what) => { const x = JSON.stringify(a), y = JSON.stringify(b); ok(x === y, what); if (x !== y) console.log(`  Studio   ${x}\n  firmware ${y}`); };

// ---------------------------------------------------------------- ui.c's tables
const ui = fs.readFileSync("firmware/src/app/ui.c", "utf8");
const plain = ui.replace(/#if BLN1_CUES\n[\s\S]*?#else\n([\s\S]*?)#endif\n/g, "$1").replace(/\/\*[\s\S]*?\*\//g, "");
const table = (re, what) => { const m = plain.match(re); if (!m) throw new Error(`ui.c: no ${what}`); return m[1]; };
const strings = (s) => [...s.matchAll(/"([^"]*)"/g)].map((m) => m[1]);
const rows = (s) => [...s.matchAll(/\{([^{}]*)\}/g)].map((m) => m[1]);
const views = table(/enum[^{]*\{\s*(V_DUB[^}]*)\}/, "views").split(",").map((s) => s.trim().split(/[ =]/)[0]).filter((s) => /^V_/.test(s));
const names = strings(table(/VIEW_NAME\[NVIEWS\] = \{([^}]*)\}/, "VIEW_NAME"));
const nameOf = (v) => names[views.indexOf(v)];
const labels = rows(table(/KNOB_LABEL\[NVIEWS\]\[4\] = \{([\s\S]*?)\};/, "KNOB_LABEL")).map(strings);
const seq = rows(table(/PG_SEQ\[9\]\[6\] = \{([\s\S]*?)\};/, "PG_SEQ")).map((r) => r.split(",").map((s) => nameOf(s.trim())));
const btn = table(/PG_BTN\[9\] = \{([^}]*)\}/, "PG_BTN").split(",").map((s) => s.trim().slice(2));

for (const [i, b] of btn.entries()) same(N.BUTTONS[b].pages, seq[i], `${b}: its pages, in the firmware's order`);
same(N.BUTTONS.SEL.pages.filter((p) => !names.includes(p)), [], "SEL: its pages are the firmware's");
const hidden = [...table(/static int page_hidden\(int v\)\s*\{([\s\S]*?)\n\}/, "page_hidden").matchAll(/V_\w+/g)].map((m) => nameOf(m[0]));
same([...N.ALL].sort(), hidden.sort(), "the pages only Pages All shows");
same(Object.fromEntries(Object.keys(N.LABELS).map((p) => [p, N.LABELS[p]])), Object.fromEntries(Object.keys(N.LABELS).map((p) => [p, labels[names.indexOf(p)]])),
  "KNOB 1-4's names on every page");
ok(N.PAGES.every((p) => N.LABELS[p] && N.buttonOf(p)), "every page has its knobs and its button");

// PRESETS, input()'s last branch: the piece (PR 83), and the synth's Level on the Play pages. (A ui.c from before it, where
// it was Energy, is not compared: the two pull requests may be merged in either order)
if (/turn\(EN_PRESET, K_ENERGY/.test(plain)) console.log("PRESETS: ui.c still has Energy there (before PR 83), not compared");
else ok(/preset_turn\(\(int\)e, 0\)/.test(plain) && N.PAGES.every((p) => N.presets({ set: { pieces: [] }, v: N.liveDefaults(), u: { piece: 0 } }, p).label === (/^Play/.test(p) ? "Level" : "Song")),
  "PRESETS: the song, the synth's Level on the Play pages");

const cc = Object.fromEntries([...table(/CC_MAP\[\] = \{([\s\S]*?)\n\};/, "CC_MAP").matchAll(/\{(\d+), (\w+)\}/g)].map((m) => [m[2], +m[1]]));
const LIVE_K = { energy: "K_ENERGY", wet: "K_DUB", drive: "K_DRIVE", eqlo: "K_EQLO", eqmid: "K_EQMID", eqhi: "K_EQHI" };
same(Object.keys(LIVE_K).map((k) => N.LIVE[k].cc), Object.values(LIVE_K).map((k) => cc[k]), "the playing knobs' MIDI controllers");
const PAR_K = { "DJ filter": "K_FILTER", Chord: "P_CHORD", Pings: "P_PINGS", Bass: "P_BASS", Drums: "P_DRUMS", "Kick level": "P_KLVL", "Hats level": "P_HATSLVL", Crackle: "P_CRACKLE",
  Reverb: "P_REVERB", Echo: "P_ECHO", Feedback: "P_FEEDBACK", "Echo time": "P_ETIME", Cloud: "P_CLOUD", Density: "P_DENSITY", Vary: "P_VARY", Hits: "P_HITS", Swing: "P_SWING", Size: "P_SIZE" };
const parCc = Object.fromEntries(Object.entries(N.PAR_CC).map(([i, c]) => [M.T.params[i].name, c]));
same(parCc, Object.fromEntries(Object.keys(parCc).map((n) => [n, cc[PAR_K[n]]])), "the set's knobs' MIDI controllers");
ok(Object.values(N.LIVE).filter((d) => d.cc).every((d) => { for (let v = d.lo; v <= d.hi; v++) if (d.lo + Math.floor((N.ccOf(d.lo, d.hi, v) * (d.hi - d.lo) + 63) / 127) !== v) return false; return true; }),
  "a controller's value lands on the knob's own");

// ---------------------------------------------------------------- the knobs, on the ready-made sets
const ctx = (set, k) => ({ set, p: set.pieces[k], v: N.liveDefaults(), u: { slot: 0, lane: 0, bar: 0, step: -1, strip: "", piece: k } });
const at = (c, v) => { c.u.strip = N.STRIPS.includes(v) ? v : ""; c.u.step = v === "Step" ? 0 : -1; return c.u.strip ? "Arrangement" : c.u.step >= 0 ? "Pattern" : v; };
const snap = (c) => JSON.stringify([c.set.pieces.map((p) => [p.par, p.chunk.pool]), c.set.glob]);
const bad = [];
let turned = 0;
for (const f of fs.readdirSync("sets").filter((x) => /\.bln1$/.test(x)).sort()) {
  const bytes = new Uint8Array(fs.readFileSync(`sets/${f}`)), n = M.openSet(bytes).pieces.length;
  for (let k = 0; k < n; k++) for (const v of [...N.PAGES, "Step", ...N.STRIPS]) {
    const c = ctx(M.openSet(bytes), k), page = at(c, v);
    if (v === "Step") M.setDrumBars(c.p, 1);
    const all = [...N.knobs(c, page), N.algorithm(c, page), N.presets(c, page), N.select(c)].filter((x) => x && !x.go);
    for (const x of all) {
      const was = x.get(), before = snap(c), hi = x.names ? x.names.length - 1 : x.hi, step = Math.max(1, Math.ceil((hi - x.lo) / 12));
      for (let t = x.lo; t <= hi; t += step) {
        x.set(t); turned++;
        if (x.get() !== t || !x.text(t)) bad.push(`${f} ${k + 1} ${v} ${x.label}: set ${t}, reads ${x.get()} "${x.text(t)}"`);
      }
      x.set(was);
      if (x.get() !== was) bad.push(`${f} ${k + 1} ${v} ${x.label}: not back at ${was}`);
      else if (snap(c) !== before && !(v === "Pattern" && x.label === "Play")) bad.push(`${f} ${k + 1} ${v} ${x.label}: turned back, something else changed`);
    }
    if (k === 0) {
      const again = M.openSet(M.saveSet(c.set));
      if (JSON.stringify(again.pieces.map((p) => p.par)) !== JSON.stringify(c.set.pieces.map((p) => p.par))) bad.push(`${f} ${v}: saved, not the same`);
    }
  }
}
ok(!bad.length, `every knob takes its values and gives them back (${turned} turns)`);
const kinds = new Map(); for (const b of bad) { const k = b.replace(/^\S+ \d+ /, "").replace(/-?\d+/g, "N"); kinds.set(k, kinds.get(k) || b); }
[...kinds.values()].slice(0, 30).forEach((b) => console.log("  " + b));

// ---------------------------------------------------------------- the keys
{
  const c = ctx(M.openSet(new Uint8Array(fs.readFileSync("sets/hauptraum.bln1"))), 0);
  ok(["Arrangement", "Play", "Pattern", "Chords", "Form"].every((p) => N.keys(c, p).length === 27), "27 keys on every page");
  N.keyPress(c, "Pattern", N.WHITE[2]);
  ok(M.stepState(c.p, 0, 0, 2) === 1 && N.keys(c, "Pattern")[N.WHITE[2]].lit, "Pattern: white 3 writes step 3, and lights");
  N.keyPress(c, "Pattern", N.WHITE[2], true);
  ok(M.stepState(c.p, 0, 0, 2) === 2, "Pattern: with a black key, its accent");
  N.keyPress(c, "Pattern", N.WHITE[2]);
  ok(M.stepState(c.p, 0, 0, 2) === 0, "Pattern: again, the step is gone");
  c.u.slot = 1; N.keyPress(c, "Chords", 0);
  ok(M.T.params.findIndex((q) => q.name === "Root 2") >= 0 && c.p.par[M.T.params.findIndex((q) => q.name === "Root 2")] === 5, "Chords: the lowest key, F, is slot 2's root");
  const was = M.inScale(c.p, 6); N.keyPress(c, "Form", 1);
  ok(M.inScale(c.p, 6) !== was, "elsewhere a key puts its note in the scale, or out");
}
if (failed) { console.log(`${failed} FAILED`); process.exit(1); }
console.log("the panel is the FM-1's");
