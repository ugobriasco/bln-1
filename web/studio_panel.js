// SPDX-License-Identifier: GPL-3.0-only
// BLN Web Studio's panel: the FM-1 without its screen, page by page (Ugo, 2026-12-23). What each knob and key does on
// each of BLN-1's pages, read from and written to the open set; what is only for playing (Energy, Wet, Drive, the EQ,
// the Play synth, the Arrangement page's keys) goes to the emulator, the page (web/bln_studio.html) sends it. No DOM.
// The FM-1 on USB as the controls (setwire.c's DONGLE): dongleAsk, readDongle, readMirror, mirrorPlace, mirrorValue, at the end.
// It follows firmware/src/app/ui.c: PG_SEQ (the pages of each button), KNOB_LABEL, VIEW_KNOB, input()'s ALGORITHM and
// PRESETS, PERF_KEY. tests/host/studio_panel_test.mjs compares it with ui.c. Notes: docs/agents/studio.md.
import * as M from "./studio_model.js";

const T = M.T, PAR = M.PAR;
const P = (name) => { const i = T.params.findIndex((q) => q.name === name); if (i < 0) throw new Error(`no value "${name}"`); return i; };

// the buttons, in the panel's two rows, and the pages each steps through; ALL: pages the FM-1 shows only with Setup's
// Pages on All
export const ROWS = [["FX", "SEL", "ENV", "LFO", "EDIT", "GLO"], ["HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"]];
export const BUTTONS = {
  FX: { about: "Dub", pages: ["Dub", "Echo"] },
  SEL: { about: "Desk", pages: ["Arrangement", "Play", "Play 2", "Play 3"] },
  ENV: { about: "Chord", pages: ["Chord", "Chord voice", "Chord filter", "Chord FM", "Chord LFO", "Chord glide"] },
  LFO: { about: "Bass", pages: ["Bass", "Bass voice", "Bass FM"] },
  EDIT: { about: "Chords", pages: ["Chords", "Walk"] },
  GLO: { about: "Set", pages: ["Set", "Setup"] },
  HOME: { about: "Form", pages: ["Form", "Song", "Key", "Drop"] },
  SAVE: { about: "Noise", pages: ["Noise", "Noise voice", "Noise LFO", "Noise glide"] },
  ARP: { about: "Pings", pages: ["Pings", "Pings voice", "Pings FM"] },
  SEQ: { about: "Drums", pages: ["Drums", "Kick", "Hats", "Pattern"] },
};
export const ALL = new Set(["Drop", "Chord FM", "Pings FM", "Bass FM", "Chord LFO", "Chord glide", "Noise LFO", "Noise glide", "Walk"]);
export const PAGES = [...ROWS[0], ...ROWS[1]].flatMap((b) => (BUTTONS[b] ? BUTTONS[b].pages : []));
export const buttonOf = (page) => Object.keys(BUTTONS).find((b) => BUTTONS[b].pages.includes(page));
export const pagesAll = (set) => !!(set.glob && set.glob.values & 2);
// a button pressed on a page: the page it shows (its first; on one of its own, the next, the ALL ones skipped on Basic)
export function press(set, page, b) {
  const pg = BUTTONS[b].pages, at = pg.indexOf(page);
  for (let j = 1; at >= 0 && j <= pg.length; j++) {
    const n = pg[(at + j) % pg.length];
    if (pagesAll(set) || !ALL.has(n)) return n;
  }
  return pg[0];
}

// KNOB 1-4 of each page, by the names its screen shows
export const LABELS = {
  Form: ["Energy", "Vary", "Motion", "Drift"], Song: ["Intro", "Main", "Outro", "Kind"], Key: ["Tempo", "Root", "Mode", "Swing"],
  Drop: ["Peak", "Release", "Bridge", "Settle"],
  Chord: ["Density", "Throws", "Change", "Vary"], "Chord voice": ["Attack", "Decay", "Colour", ""],
  "Chord filter": ["Cutoff", "Reso", "Env", "Env decay"], "Chord FM": ["Algo", "Ratio", "Feedback", "Colour"],
  "Chord LFO": ["Drift", "Wave", "Rate", "Target"], "Chord glide": ["Target", "Amount", "Direction", "Span"],
  Pings: ["Density", "Vary", "Octave", "Tone"], "Pings voice": ["Octave", "Tone", "Length", "Bend"], "Pings FM": ["Algo", "Ratio", "Feedback", "Upper"],
  Bass: ["Groove", "Vary", "Density", "Fifth"], "Bass voice": ["Octave", "Shape", "Gate", "Glide"], "Bass FM": ["Algo", "Ratio", "Feedback", "Bite"],
  Drums: ["Kick", "Hits", "Vary", "Pickup"], Kick: ["Tune", "Length", "Punch", "Rumble"], Hats: ["Level", "Tone", "Length", "Roll"],
  Pattern: ["Lane", "Accent", "Chance", "Play"], Step: ["Accent", "Pitch", "Chance", "Sound"],
  Noise: ["Density", "Vary", "Air", "Tone"], "Noise voice": ["Air", "Tone", "Decay", "Width"],
  "Noise LFO": ["Drift", "Wave", "Rate", "Target"], "Noise glide": ["Target", "Amount", "Direction", "Span"],
  Dub: ["Echo", "Echo time", "Feedback", "Reverb"], Echo: ["Blur", "Tone", "Size", "Cloud"],
  Chords: ["Slot", "Chord", "Type", "Play"], Walk: ["Walk", "Change", "", ""],
  Set: ["Mode", "Transition", "Store", "Load"], Setup: ["Tune", "MIDI", "Pages", "Values"],
  Arrangement: ["Spread", "Shape", "Wet", "Duck"], Play: ["Voice", "Cutoff", "Drive", "Crush"], "Play 2": ["Filter", "Env", "Sync", "Loop"], "Play 3": ["Attack", "Decay", "Sustain", "Release"],
};
// the strips: a key of the Arrangement page held (white 1-8, black 9-11)
export const STRIPS = ["Chord strip", "Synth strip", "Pings strip", "Bass strip", "Kick strip", "Hats strip", "Noise strip", "Master EQ", "U1", "U2", "U3"];
const STRIP_LABELS = (s) => (s === "Synth strip" ? ["Level", "Cutoff", "Drive", "Crush"] : s === "Master EQ" ? ["Low", "Mid", "High", ""]
  : /^U/.test(s) ? ["Sound", "Pitch", "Sync", "Echo"] : ["Level", "Echo", "Plate", "Filter"]);

// ---------------------------------------------------------------- for playing: nothing the set keeps
// each: its range, where the firmware starts it, its text; cc: the MIDI controller (channel 1) that sets it (ui.c's
// CC_MAP); the synth's have none: they are turned (SYN_ENC)
const pm = (v) => (v ? (v < 0 ? "-" : "+") + Math.abs(v) * 2 : "0"), offNum = (v) => (v ? String(v) : "Off");
const db = (v) => { if (v <= -50) return "Kill"; const d = v >= 0 ? v * 6 / 50 : 40 * Math.log10(1 + v / 50), r = Math.sign(d) * Math.round(Math.abs(d)); return r > 0 ? "+" + r : r ? String(r) : "0"; };
const LOOPS = ["1 bar", "2 bars", "4 bars"], SYNCS = ["Off", "1/16", "8th", "Beat"], FILTS = ["Low-pass", "Band-pass", "High-pass", "Notch"],
  ms = (t) => (t < 99.5 ? `${Math.round(t)} ms` : t < 995 ? `0.${String(Math.round(t / 10)).padStart(2, "0")} s` : `${(Math.round(t / 100) / 10).toFixed(1)} s`), VOICES = T.params[PAR.CHORD_VOICE].text;
export const LIVE = {
  energy: { cc: 28, lo: -50, hi: 50, def: 0, text: pm, help: "Sparse and dry, to busy and bright. For playing: not saved" },
  wet: { cc: 27, lo: -50, hi: 50, def: 0, text: pm, help: "The whole music dry, or drowned. For playing: not saved" },
  drive: { cc: 36, lo: 0, hi: 50, def: 0, text: (v) => String(v * 2), help: "The crescendo, the BPM kept. For playing: not saved" },
  eqlo: { cc: 30, lo: -50, hi: 50, def: 0, text: db, help: "The bass and the kick; left: killed" },
  eqmid: { cc: 31, lo: -50, hi: 50, def: 0, text: db, help: "The middle; left: killed" },
  eqhi: { cc: 32, lo: -50, hi: 50, def: 0, text: db, help: "The hats and the air; left: killed" },
  voice: { lo: 0, hi: 6, def: 0, text: (v) => VOICES[v], names: VOICES, said: "VOICE", help: "Saws, Keys, Organ, Pad, Bell, Wheel, Noise" },
  cut: { lo: 0, hi: 100, def: 60, text: String, said: "CUTOFF", help: "The filter: dark to bright" },
  sdrive: { lo: 0, hi: 100, def: 0, text: offNum, said: "DRIVE", help: "Clean, to overdriven" },
  crush: { lo: 0, hi: 100, def: 0, text: offNum, said: "CRUSH", help: "Clean, to bitcrushed lo-fi" },
  res: { lo: 0, hi: 100, def: 30, text: String, said: "RESO", help: "The filter's resonance" },
  sync: { lo: 0, hi: 3, def: 0, text: (v) => SYNCS[v], names: SYNCS, said: "SYNC", help: "Off: at once. Else on the groove's next step" },
  loop: { lo: 0, hi: 2, def: 1, text: (v) => LOOPS[v], names: LOOPS, said: "LOOP", help: "REC's loop: 1, 2 or 4 bars" },
  level: { lo: 0, hi: 100, def: 60, text: String, said: "LEVEL", help: "The synth against the rest" },
  // (Ugo, 2026-12-27) Play 2's filter kind and Env, Play 3's envelope: amb.c's syn_apply, ui.c's knob_text
  filt: { lo: 0, hi: 3, def: 0, text: (v) => FILTS[v], names: FILTS, said: "FILTER", help: "Low-pass, Band-pass, High-pass, Notch" },
  env: { lo: 0, hi: 100, def: 50, text: String, said: "ENV", help: "How far each note opens the filter" },
  att: { lo: 0, hi: 100, def: 21, text: (v) => ms(2 ** (10.966 * v / 100)), said: "ATTACK", help: "How fast a note rises: 1 ms to 2 s" },
  dec: { lo: 0, hi: 100, def: 57, text: (v) => ms(10 * 2 ** (8.644 * v / 100)), said: "DECAY", help: "How fast it falls to Sustain" },
  sus: { lo: 0, hi: 100, def: 70, text: String, said: "SUSTAIN", help: "The level a held note keeps" },
  rel: { lo: 0, hi: 100, def: 62, text: (v) => ms(10 * 2 ** (8.644 * v / 100)), said: "RELEASE", help: "How long it rings once let go" },
};
export const liveDefaults = () => Object.fromEntries(Object.entries(LIVE).map(([k, d]) => [k, d.def]));
// the controller's value (0..127) that sets a knob of range lo..hi to v: cc_in's rounding, turned round
export function ccOf(lo, hi, v) {
  for (let c = 0; c < 128; c++) if (lo + Math.floor((c * (hi - lo) + 63) / 127) === v) return c;
  return Math.round((v - lo) * 127 / (hi - lo));
}
// the piece's values that have a controller too (CC_MAP): heard at once, before the set is loaded again
export const PAR_CC = Object.fromEntries([["DJ filter", 1], ["Chord", 20], ["Pings", 21], ["Bass", 22], ["Drums", 23], ["Kick level", 24], ["Hats level", 25], ["Crackle", 26],
  ["Reverb", 91], ["Echo", 92], ["Feedback", 93], ["Echo time", 94], ["Cloud", 95], ["Density", 102], ["Vary", 103], ["Hits", 104], ["Swing", 105], ["Size", 106]].map(([n, cc]) => [P(n), cc]));
// the synth's knobs, by the page the emulator is on: the encoder (web_enc's number) and the value a click moves
export const SYN_ENC = {
  Play: { voice: [3, 1], cut: [4, 1], sdrive: [5, 1], crush: [6, 1], res: [1, 2], level: [2, 2] },
  "Play 2": { filt: [3, 1], env: [4, 1], sync: [5, 1], loop: [6, 1], res: [1, 2], level: [2, 2] },
  "Play 3": { att: [3, 1], dec: [4, 1], sus: [5, 1], rel: [6, 1], res: [1, 2], level: [2, 2] },
  "Synth strip": { level: [3, 1], cut: [4, 1], sdrive: [5, 1], crush: [6, 1] },
};
// "Cutoff 61", as the firmware tells a screen reader: { id, v }, or null
export function heardSynth(text) {
  for (const [id, d] of Object.entries(LIVE)) {
    if (!d.said || !text.toUpperCase().startsWith(d.said + " ")) continue;
    const t = text.slice(d.said.length + 1).trim(), v = d.names ? d.names.findIndex((x) => x.toUpperCase() === t.toUpperCase()) : t === "Off" ? 0 : /^\d+$/.test(t) ? +t : -1;
    return v < 0 ? null : { id, v };
  }
  return null;
}

// ---------------------------------------------------------------- packed values
// the Drop's stages (amb.c en_ds_len, en_ds_put): 3 bits each, xor the defaults
const DS_DEF = 16970, DESC = P("Descent");
export const dropLen = (p, s) => ((p.par[DESC] ^ DS_DEF) >> (3 * s)) & 7;
export function setDropLen(p, s, n) { p.par[DESC] = (((p.par[DESC] ^ DS_DEF) & ~(7 << (3 * s))) | (n << (3 * s))) ^ DS_DEF; }
// a step's own 11 bits (amb.c en_dstep): pitch 5 (signed), chance 3, sound 3
const DSTEP = P("Step data"), DSTEP_W = 55, CHANCES = [0, 10, 25, 33, 50, 66, 75, 100];
export function stepOwn(p, d, st) {
  const b = 11 * (16 * d + st), i = b >> 4, w = (p.par[DSTEP + i] & 0xffff) + (i + 1 < DSTEP_W ? (p.par[DSTEP + i + 1] & 0xffff) * 65536 : 0);
  const f = Math.floor(w / 2 ** (b & 15)) & 0x7ff;
  return { pitch: ((f & 31) ^ 16) - 16, chance: (f >> 5) & 7, sound: (f >> 8) & 7 };
}
export function setStepOwn(p, d, st, o) {
  const f = (o.pitch & 31) | (o.chance << 5) | (o.sound << 8), b = 11 * (16 * d + st);
  for (let k = 0; k < 11; k++) {
    const i = (b + k) >> 4, m = 1 << ((b + k) & 15), w = p.par[DSTEP + i] & 0xffff, n = (f >> k) & 1 ? w | m : w & ~m;
    p.par[DSTEP + i] = n > 32767 ? n - 65536 : n;
  }
}

// ---------------------------------------------------------------- the knobs
// c: { set, p (the open piece), v (the live values, liveDefaults()), u: { slot, lane, bar, step (-1: none), strip (""),
// piece } }. A knob: { label, help, lo, hi, def, get(), set(v), text(v), live: its id in LIVE } or { label, help, go }
// (a place to go to: the FM-1's own sets), or null (nothing there)
const byPage = M.pages();
const par = (c, i, label, help) => { const q = M.info(i); return { label, help: help || (q.at[0] || [])[2] || q.name, lo: q.lo, hi: q.hi, def: q.def, i,
  get: () => c.p.par[i], set: (v) => M.setPar(c.p, i, v), text: (v) => M.show(i, v) }; };
const live = (c, id, label) => { const d = LIVE[id]; return { label, help: d.help, lo: d.lo, hi: d.hi, def: d.def, live: id, get: () => c.v[id], set: (v) => { c.v[id] = v; }, text: d.text }; };
const list = (label, help, names, get, set, def = 0) => ({ label, help, lo: 0, hi: names.length - 1, def, get, set, text: (v) => names[v] ?? "" });
const glob = (c, label, help, names, get, set) => (c.set.glob ? list(label, help, names, get, set) : null);
const everyPiece = (c, i, label, help) => ({ ...par(c, i, label, help), set: (v) => { for (const p of c.set.pieces) M.setPar(p, i, v); if (c.set.glob) c.set.glob.par[i] = M.clamp(i, v); } });
const KDENS = P("Kick density"), KSHAPE = [100, 75, 50, -1, 25];
const MODES = T.params[PAR.MODE].text, MODE_ORDER = ["Minor", "Major", "Dorian", "Mixolyd.", "Pent min", "Pent maj", "Phrygian", "Lydian", "Hirajosh", "In", "Iwato", "Yo", "Insen"].map((n) => MODES.indexOf(n));
const ROOT1 = P("Root 1"), KIND1 = P("Kind 1"), TYPE1 = P("Type 1"), CHANCE0 = P("Kick chance");
const bars8 = (v) => (v ? `${v * 8} bars` : "Off");
const drop = (c, s, label, help, def) => ({ label, help, lo: 0, hi: 7, def, get: () => dropLen(c.p, s), set: (v) => setDropLen(c.p, s, v), text: bars8 });
const kindText = (c) => (v) => (!v && c.p.par[ROOT1 + c.u.slot] ? "Walk" : M.show(KIND1, v));
function setKind(c, v) {
  const k = c.u.slot, p = c.p;
  if (v && !p.par[KIND1 + k]) p.par[ROOT1 + k] = p.par[PAR.ROOT];   // (a gap's, or the walk's: the root yours from here)
  M.setPar(p, KIND1 + k, v);
  if (!v) p.par[ROOT1 + k] = p.par[TYPE1 + k] = 0;
}
const walkKnob = (c, label = "Walk") => list(label, "Home, Wander, Free, or Prog techno", M.WALKS, () => M.WALKS.indexOf(M.walk(c.p)), (v) => M.setChordPlay(c.p, M.chordPlay(c.p), M.WALKS[v]));
const stepOn = (c) => { if (!M.stepState(c.p, c.u.lane, c.u.bar, c.u.step)) M.setStep(c.p, c.u.lane, c.u.bar, c.u.step, 1); };
const ownKnob = (c, key, label, help, lo, hi, text) => ({ label, help, lo, hi, def: 0, get: () => stepOwn(c.p, c.u.lane, c.u.step)[key],
  set: (v) => { stepOn(c); setStepOwn(c.p, c.u.lane, c.u.step, { ...stepOwn(c.p, c.u.lane, c.u.step), [key]: v }); }, text });

const OWN = {                                     // the knobs that are not one value of the piece, by page
  Form: { Energy: (c) => live(c, "energy", "Energy") },
  Arrangement: { Wet: (c) => live(c, "wet", "Wet") },
  Play: { Voice: (c) => live(c, "voice", "Voice"), Cutoff: (c) => live(c, "cut", "Cutoff"), Drive: (c) => live(c, "sdrive", "Drive"), Crush: (c) => live(c, "crush", "Crush") },
  "Play 2": { Filter: (c) => live(c, "filt", "Filter"), Env: (c) => live(c, "env", "Env"), Sync: (c) => live(c, "sync", "Sync"), Loop: (c) => live(c, "loop", "Loop") },
  "Play 3": { Attack: (c) => live(c, "att", "Attack"), Decay: (c) => live(c, "dec", "Decay"), Sustain: (c) => live(c, "sus", "Sustain"), Release: (c) => live(c, "rel", "Release") },
  Key: { Mode: (c) => list("Mode", "The scale: Minor, Dorian, ...", MODE_ORDER.map((m) => MODES[m]), () => Math.max(0, MODE_ORDER.indexOf(c.p.par[PAR.MODE])), (v) => M.setMode(c.p, MODE_ORDER[v])) },
  Drop: { Peak: (c) => drop(c, 0, "Peak", "After the Drop: full power, in phrases", 2), Release: (c) => drop(c, 1, "Release", "Easing back from the peak; 0: skip", 1),
    Bridge: (c) => drop(c, 2, "Bridge", "Held and hypnotic, echo and space up", 1), Settle: (c) => drop(c, 3, "Settle", "A steady groove, less drama", 1) },
  Drums: { Kick: (c) => list("Kick", "The kick's shape, Vary its wander", ["Four", "Ghost", "Half", "Drop", "One"],
    () => { const v = c.p.par[KDENS]; return v < 0 ? 3 : [4, 4, 2, 1, 0][Math.min(4, (v + 12) / 25 | 0)]; }, (v) => { c.p.par[KDENS] = KSHAPE[v]; }) },
  Pattern: {
    Lane: (c) => list("Lane", "The lane you're writing", M.LANES, () => c.u.lane, (v) => { c.u.lane = v; }),
    Chance: (c) => ({ ...par(c, CHANCE0 + c.u.lane, "Chance", "How likely the lane's steps play"), text: (v) => v + "%" }),
    Play: (c) => list("Play", "Auto, or your own: 1, 2 or 4 bars", ["Auto", "1 bar", "2 bars", "4 bars"], () => c.p.par[PAR.DRUM_PLAY], (v) => { M.setDrumBars(c.p, M.BARS[v]); c.u.bar = Math.min(c.u.bar, Math.max(0, M.BARS[v] - 1)); }) },
  Step: {
    Accent: (c) => list("Accent", "This step louder than the rest, or not", ["Off", "On"], () => (M.accent(c.p, c.u.lane, c.u.step) ? 1 : 0), (v) => M.setStep(c.p, c.u.lane, c.u.bar, c.u.step, v ? 2 : 1)),
    Pitch: (c) => ownKnob(c, "pitch", "Pitch", "This step's pitch, in semitones", -12, 12, (v) => (v > 0 ? "+" + v : String(v))),
    Chance: (c) => ownKnob(c, "chance", "Chance", "How likely it plays; Lane: the lane's", 0, 7, (v) => (v ? CHANCES[v] + "%" : "Lane")),
    Sound: (c) => ownKnob(c, "sound", "Sound", "Its sound: the lane's, or a kit's", 0, 5, (v) => (v ? M.KITS[v - 1] : "Lane")) },
  Chords: {
    Slot: (c) => list("Slot", "The slot you're writing", ["1", "2", "3", "4", "5", "6", "7", "8"], () => c.u.slot, (v) => { c.u.slot = v; }),
    Chord: (c) => ({ ...par(c, KIND1 + c.u.slot, "Chord", "Its kind (Empty: a gap)"), set: (v) => setKind(c, v), text: kindText(c) }),
    Type: (c) => ({ ...par(c, TYPE1 + c.u.slot, "Type", "Triad, 6, 7, Maj7, 9, 11, Add9"), set: (v) => { if (!c.p.par[KIND1 + c.u.slot]) setKind(c, 2); M.setPar(c.p, TYPE1 + c.u.slot, v); } }),
    Play: (c) => list("Play", "Hold, loop the slots, or walk", ["Hold", "Loop", "Walk"], () => ["Hold", "Loop", "Walk"].indexOf(M.chordPlay(c.p)),
      (v) => { M.setChordPlay(c.p, ["Hold", "Loop", "Walk"][v]); if (v === 2 && c.p.par[PAR.CHANGE] === 6) M.setPar(c.p, PAR.CHANGE, 2); }) },
  Walk: { Walk: (c) => walkKnob(c) },
  Set: {
    Transition: (c) => glob(c, "Transition", "A set's hand-over: LP, Segue or Mix", ["LP", "Segue", "Mix", "Mix 4", "Mix 16"], () => c.set.glob.trans, (v) => { c.set.glob.trans = v; }),
    Store: () => ({ label: "Store", help: "The FM-1's own sets: send this one there", go: "fm1" }),
    Load: () => ({ label: "Load", help: "The FM-1's own sets: load or read one", go: "fm1" }) },
  Setup: {
    Tune: (c) => everyPiece(c, P("Tune"), "Tune", "Fine tuning, in cents, for every song"),
    MIDI: (c) => everyPiece(c, T.params.find((q) => q.at.some((a) => a[0] === "Setup" && a[1] === "MIDI")).i, "MIDI", "Sync: follow a clock. Out: send"),
    Pages: (c) => glob(c, "Pages", "Basic: the main pages. All: every page", ["Basic", "All"], () => (c.set.glob.values >> 1) & 1, (v) => { c.set.glob.values = (c.set.glob.values & ~2) | (v << 1); }),
    Values: (c) => glob(c, "Values", "The knobs' numbers: shown a moment, or always", ["Peek", "Always"], () => c.set.glob.values & 1, (v) => { c.set.glob.values = (c.set.glob.values & ~1) | v; }) },
};
const SYN_STRIP = ["level", "cut", "sdrive", "crush"], EQ_STRIP = ["eqlo", "eqmid", "eqhi"];
export const shown = (c, page) => (c.u.strip && page === "Arrangement" ? c.u.strip : c.u.step >= 0 && page === "Pattern" ? "Step" : page);
export function knobs(c, page) {
  const v = shown(c, page), labels = LABELS[v] || STRIP_LABELS(v);
  return labels.map((label, k) => {
    if (!label) return null;
    if (v === "Synth strip") return live(c, SYN_STRIP[k], label);
    if (v === "Master EQ") return live(c, EQ_STRIP[k], label);
    if (/^U\d$/.test(v)) {
      const s = +v[1], q = T.sirens[s].knobs[k];
      return c.set.glob ? { label, help: `${T.sirens[s].tap}; ${T.sirens[s].held}`, lo: q.lo, hi: q.hi, def: q.def, get: () => M.sirenKnob(c.set, s, k), set: (x) => M.setSirenKnob(c.set, s, k, x), text: (x) => M.sirenText(s, k, x) } : null;
    }
    if (OWN[v] && OWN[v][label]) return OWN[v][label](c);
    const x = (byPage[v] || []).find((q) => q.label === label);
    if (!x) throw new Error(`${v}: no knob "${label}" in the firmware's table`);
    const k4 = k === 3 && / glide$/.test(v) && M.show(x.i - 1, c.p.par[x.i - 1]) === "Wander";
    return par(c, x.i, k4 ? "Period" : label, x.help);
  });
}
// the left knobs. ALGORITHM: the layer's voice, else Drive; PRESETS: the song (Ugo, 2026-12-23, PR 83; Energy for a day), on the Play
// pages the synth's Level
const LAYER = { ENV: PAR.CHORD_VOICE, ARP: PAR.PING_VOICE, LFO: PAR.BASS_VOICE, SAVE: PAR.NOISE };
export function algorithm(c, page) {
  const v = shown(c, page), b = buttonOf(page), at = (pg, label) => byPage[pg].find((q) => q.label === label).i;
  if (/^Play( \d)?$/.test(v)) return live(c, "res", "Reso");
  if (v === "Drop") return drop(c, 4, "Lock in", "The groove held at the piece's energy", 4);
  if (/ (glide|LFO)$/.test(v)) return par(c, at(v, "Target"), "Target", "What it moves");
  if (v === "Pattern" || v === "Step") return list("Lane sound", "The lane's sound alone, any kit's", M.KITS, () => (M.laneSound(c.p, c.u.lane) || c.p.par[PAR.KIT] + 1) - 1,
    (k) => M.setLaneSound(c.p, c.u.lane, k === c.p.par[PAR.KIT] ? 0 : k + 1));
  if (b === "EDIT") return walkKnob(c);
  if (v === "Setup") return glob(c, "Lights", "On: keys and glow. Keys: keys only", ["Off", "On", "Keys"], () => c.set.glob.leds, (x) => { c.set.glob.leds = x; });
  if (v === "Set") return par(c, PAR.TEMPO, "Tempo", "The song's tempo");
  if (b === "SEQ") return { ...par(c, PAR.KIT, "Kit", "The whole kit"), set: (k) => { M.setPar(c.p, PAR.KIT, k); c.p.par[PAR.DRUM_SOUNDS] = 0; } };
  if (LAYER[b] !== undefined) return par(c, LAYER[b], b === "SAVE" ? "Noise" : "Voice", "Its sound");
  return live(c, "drive", "Drive");
}
export function presets(c, page) {
  if (/^Play( \d)?$/.test(page)) return live(c, "level", "Level");
  return { label: "Song", help: "The song (on the FM-1, playing: the next one, blended in)", lo: 0, hi: c.set.pieces.length - 1, def: null, get: () => c.u.piece, set: (v) => { c.u.piece = v; }, text: (v) => (c.set.pieces[v] || {}).name || String(v + 1), song: true, pick: true };
}
export function select(c) {
  const d = T.macros.find((m) => m.name === "Filter");
  return { ...par(c, P("DJ filter"), "DJ filter", "Shut: under water. Open: thin"), text: (v) => d.text[v - d.lo] };
}
// OCT- / OCT+: what a press moves on this page: { what, step(d) }, or null (nothing; the Play pages' octave: the emulator)
const LEVELS = { ENV: PAR.CHORD, ARP: PAR.PINGS, LFO: PAR.BASS, SEQ: P("Drums"), SAVE: PAR.NOISE_LEVEL };
const STRIP_LEVEL = { "Chord strip": PAR.CHORD, "Pings strip": PAR.PINGS, "Bass strip": PAR.BASS, "Kick strip": PAR.KICK, "Hats strip": PAR.HATS, "Noise strip": PAR.NOISE_LEVEL };
export function octave(c, page) {
  const v = shown(c, page), i = STRIP_LEVEL[v] ?? LEVELS[buttonOf(page)];
  if (v === "Pattern" || v === "Step") return { what: "Bar", step: (d) => { c.u.bar = Math.max(0, Math.min(Math.max(1, M.drumBars(c.p)) - 1, c.u.bar + d)); }, text: () => `Bar ${c.u.bar + 1}` };
  if (i !== undefined) return { what: "Level", step: (d) => M.setPar(c.p, i, c.p.par[i] + 5 * d), text: () => `Level ${c.p.par[i]}` };
  if (page === "Arrangement") return { what: "Tempo", step: (d) => M.setPar(c.p, PAR.TEMPO, c.p.par[PAR.TEMPO] + d), text: () => `${c.p.par[PAR.TEMPO]} BPM` };
  if (/^Play( \d)?$/.test(page)) return { what: "Octave", emu: true };
  return null;
}

// ---------------------------------------------------------------- the 27 keys: F3 to G5, 16 white and 11 black
export const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26], BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25];
export const BLACK_AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14];
const NOTE = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"];
export const pitchClass = (k) => (k + 5) % 12;
export const DESK_WHITE = [
  ["Chord", "Mute the chord; held: its strip"], ["Synth", "Mute the Play synth; held: its strip"], ["Pings", "Mute the pings; held: their strip"], ["Bass", "Mute the bass; held: its strip"],
  ["Kick", "Mute the kick; held: its strip"], ["Hats", "Mute the hats; held: their strip"], ["Noise", "Mute the noise; held: its strip"], ["EQ", "Held: the master EQ"],
  ["Echo", "Held: the echo"], ["Open", "Held: the filter opens"], ["Shut", "Held: the filter shuts"], ["Cut", "Held: the kick cut"],
  ["Riser", "Held: a riser"], ["False stop", "Held: everything stops, till you let go"], ["Wash", "Held: a wash"], ["Stutter", "Held: a stutter"]];
export const DESK_BLACK = [
  ["Solo chord", "Solo the chord; held: throw it into the echo; twice: throw the synth"], ["Solo pings", "Solo the pings; held: throw them"], ["Solo bass", "Solo the bass; held: throw it"],
  ["Solo kick", "Solo the kick; held: throw it"], ["Solo hats", "Solo the hats; held: throw them"],
  ["S1 Drop", "The Drop; held: the outro; held + white 1-4: Drop 1-4"], ["S2 Tunnel", "The Tunnel scene"], ["S3 Rebuild", "The Rebuild scene"],
  ["U1", "Sound key 1; held: its knobs"], ["U2", "Sound key 2; held: its knobs"], ["U3", "Sound key 3; held: its knobs"]];
// the strip a held key opens ("": none)
export const stripOf = (k) => { const w = WHITE.indexOf(k), b = BLACK.indexOf(k); return w >= 0 && w < 8 ? STRIPS[w] : b >= 8 ? STRIPS[b] : ""; };
// a page's keys: [{ label, help, lit, root }], and who takes a press: "desk", "synth" (the emulator), "steps", "slot", "scale"
export const keysMode = (page) => (page === "Arrangement" ? "desk" : /^Play( \d)?$/.test(page) ? "synth" : page === "Pattern" ? "steps" : page === "Chords" ? "slot" : "scale");
export function keys(c, page) {
  const mode = keysMode(page), root = c.p.par[PAR.ROOT], slotRoot = c.p.par[KIND1 + c.u.slot] ? c.p.par[ROOT1 + c.u.slot] : -1;
  return Array.from({ length: 27 }, (_, k) => {
    const w = WHITE.indexOf(k), b = BLACK.indexOf(k), n = pitchClass(k), name = NOTE[n];
    if (mode === "desk") {
      const [label, help] = w >= 0 ? DESK_WHITE[w] : DESK_BLACK[b], u = b - 7;
      return { label: b >= 8 && c.set.glob ? `U${u} ${M.sirenText(u, 0, M.sirenKnob(c.set, u, 0))}` : label, help };
    }
    if (mode === "steps") return w < 0 ? { label: "", help: "Held with a white key: accent that step" }
      : { label: String(w + 1), help: `Step ${w + 1}: a press on or off, Shift accents, held its own knobs`, lit: M.stepState(c.p, c.u.lane, c.u.bar, w) > 0, acc: M.stepState(c.p, c.u.lane, c.u.bar, w) === 2, root: c.u.step === w };
    if (mode === "slot") return { label: name, help: `${name}: slot ${c.u.slot + 1}'s root`, lit: n === slotRoot };
    if (mode === "synth") return { label: name, help: `Play ${name}` };
    return { label: name, help: n === root ? `${name}: the root stays` : `${name}: in the scale, or out`, lit: M.inScale(c.p, n), root: n === root };
  });
}
// a key pressed where the set takes it: what to say ("": nothing special)
export function keyPress(c, page, k, accent = false) {
  const mode = keysMode(page), n = pitchClass(k);
  if (mode === "steps") {
    const s = WHITE.indexOf(k);
    if (s < 0) return "";
    const v = M.stepState(c.p, c.u.lane, c.u.bar, s);
    M.setStep(c.p, c.u.lane, c.u.bar, s, accent ? (v === 2 ? 1 : 2) : v ? 0 : 1);
    return "";
  }
  if (mode === "slot") { if (!c.p.par[KIND1 + c.u.slot]) setKind(c, 2); c.p.par[ROOT1 + c.u.slot] = n; return ""; }
  if (mode === "scale") return M.toggleNote(c.p, n);
  return "";
}

// ---------------------------------------------------------------- the FM-1 as the controls (Ugo, 2026-12-27: "it needs to
// control studio only"). DONGLE (ui.c's sxw_dongle_io): what the FM-1 shows, and what's done on it. Then what the emulator,
// given that, did (ui.c's sxw_mirror) read, and put in the set
const plain = (s, n) => String(s ?? "").replace(/[−–—]/g, "-").replace(/½/g, ".5").replace(/[^ -~]+/g, " ").trim().slice(0, n);
export function dongleAsk(c, { btn = 0, keys = 0, said = "" }) {
  const { page, strip, step, lane } = c.u;
  const four = knobs(c, page).map((k) => {
    if (!k) return ["", ""];
    let v = "";
    try { if (k.get) v = k.text(k.get()); } catch (_) { v = ""; }
    return [plain(k.label, 8), plain(v, 7)];
  });
  const text = [plain(strip || (step >= 0 ? `${M.LANES[lane]} ${step + 1}` : page), 14), plain(c.p.name, 12), plain(said, 22), ...four.flat()].join("\0") + "\0";
  return [2, btn & 255, btn >> 8 & 255, keys & 255, keys >>> 8 & 255, keys >>> 16 & 255, keys >>> 24, ...[...text].slice(0, 120).map((x) => x.charCodeAt(0))];
}
// { btn, keys: down now; master 0..64; enc: clicks since (SELECT, ALGORITHM, PRESETS, KNOB 1-4); events: as readMirror's }
export function readDongle(b) {
  if (b.length < 16 || b[0] < 15 || b.length < b[0] + 1) return null;
  return { btn: b[1] | b[2] << 8, keys: (b[3] | b[4] << 8 | b[5] << 16 | b[6] << 24) >>> 0, master: b[7], enc: [...b.slice(8, 15)].map((x) => x - 64), events: readEvents(b, b[0])[0] };
}
function readEvents(b, at) {
  const out = [];
  for (let n = b[at++]; n > 0 && at < b.length; n--) {
    const c = b[at] & 0x7f, down = !!(b[at++] & 0x80);
    out.push(c < 27 ? { key: c, down } : c < 32 + BUTTON_NAMES.length ? { btn: BUTTON_NAMES[c - 32], down } : { did: ["saved", "reset"][c - 32 - BUTTON_NAMES.length] || "" });
  }
  return [out, at];
}
// ui.c's V_*, in order (VIEW_NAME); "Strip", "Siren" and "Step" are held keys' knobs, on their page here
export const VIEWS = ["Form", "Chord", "Pings", "Bass", "Drums", "Dub", "Setup", "Mix", "Chord voice", "Pings voice", "Bass voice", "Kick", "Chord FM", "Pings FM", "Bass FM",
  "Chords", "Pattern", "Arrangement", "Key", "Noise", "Echo", "Noise space", "Chord LFO", "Noise LFO", "Hats", "Noise voice", "Strip", "Song", "Set", "Walk", "Siren", "Chord filter",
  "Step", "Chord glide", "Noise glide", "Drop", "Play", "Play 2", "Play 3"];
const STRIP_PART = ["Chord strip", "Pings strip", "Bass strip", "Kick strip", "Hats strip", "Noise strip", "Synth strip", "Master EQ"];
// 0x4000 +: the playing knobs, as LIVE names them; the Play synth's in EN_SY_*'s order
export const MIRROR_LIVE = ["energy", "wet", "drive", "eqlo", "eqmid", "eqhi", "voice", "cut", "res", "sdrive", "crush", "level", "sync", "loop", "filt", "env", "att", "dec", "sus", "rel"];
export const BUTTON_NAMES = ["FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"];
// events: { key, down } or { btn, down } or { did: "saved" | "reset" }; values: [index, value]
export function readMirror(b) {
  const u16 = (i) => b[i] | (b[i + 1] << 8), u32 = (i) => (u16(i) | (u16(i + 2) << 16)) >>> 0;
  if (b.length < 29 || b[0] < 28 || b.length < b[0] + 1) return null;
  const m = { view: b[1], piece: b[2], playing: !!(b[3] & 1), perf: !!(b[3] & 2), flags: b[3] & 28, synthMuted: !!(b[3] & 16), part: b[4], slot: b[5] & 15, lane: b[5] >> 4, step: b[6] & 15, bar: b[6] >> 4,
    oct: b[7] - 2, mutes: b[8], solo: b[9], master: b[10], beat: b[11], moves: u16(12), pfx: u16(14), btn: u16(16), keys: u32(18), litBtn: u16(22), litKeys: u32(24), events: [], values: [] };
  let at;
  [m.events, at] = readEvents(b, b[0]);
  for (; at + 4 <= b.length; at += 4) { const v = u16(at + 2); m.values.push([u16(at), v > 32767 ? v - 65536 : v]); }
  return m;
}
// where the FM-1 stands: { page, strip, step }, or null (a page the Studio doesn't have)
export function mirrorPlace(m) {
  const v = VIEWS[m.view];
  if (v === "Strip") return { page: "Arrangement", strip: STRIP_PART[m.part] || "", step: -1 };
  if (v === "Siren") return { page: "Arrangement", strip: m.part >= 1 && m.part <= 3 ? `U${m.part}` : "", step: -1 };
  if (v === "Step") return { page: "Pattern", strip: "", step: m.step };
  return PAGES.includes(v) ? { page: v, strip: "", step: -1 } : null;
}
// a value changed on the FM-1, as it stands there: what it was put in: "set" (kept with it), the id of a playing knob, or ""
const EVERY = new Set([P("Tune"), T.params.find((q) => q.at.some((a) => a[0] === "Setup" && a[1] === "MIDI")).i]);
export function mirrorValue(c, i, v) {
  const g = c.set.glob, id = MIRROR_LIVE[i - 0x4000];
  if (id) { c.v[id] = v; return id; }
  if (i < c.p.par.length) {
    for (const p of EVERY.has(i) ? c.set.pieces : [c.p]) M.setPar(p, i, v);
    if (g && EVERY.has(i)) g.par[i] = M.clamp(i, v);
    return "set";
  }
  if (i === 0x4100) { c.p.chunk.pool = v & 0xfff; return "set"; }
  if (!g) return "";
  if (i === 0x4101) g.leds = v;
  else if (i === 0x4102) g.values = v & 15;
  else if (i === 0x4103) g.trans = v;
  else if (i >= 0x8000 && i < 0x8000 + g.sir.length) g.sir[i - 0x8000] = v;
  else return "";
  return "set";
}
