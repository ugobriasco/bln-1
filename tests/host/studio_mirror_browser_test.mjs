// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, Ugo 2026-12-27) the FM-1 mirrored in BLN Web Studio, end to end: the Studio page in a headless Chrome, its Web
// MIDI a fake "FM-1" wired to the host simulator. What's pressed and turned on the simulator shows and acts on the page: its
// pages, knobs, song, strips, steps, saving; and, where the emulator has been built (build/emu/amb.wasm: web/emu/build.sh),
// PLAY, the mutes, dub hold, the Play pages' keys and the volume in it.
//   node tests/host/studio_mirror_browser_test.mjs [chrome] [SHOTDIR]
import { spawn } from "child_process";
import fs from "fs";
import os from "os";
import path from "path";
import { HostLink, HOST } from "./hostlink.mjs";

const chrome = process.argv[2] || "chromium";
const shots = process.argv[3];
const HTTP = 20000 + (process.pid % 10000), CDP = 30000 + (process.pid % 10000);
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let fails = 0;
const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
if (!fs.existsSync(HOST)) { console.log("no build/host/amb_host: run host/build_host.sh"); process.exit(1); }

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-mirror-"));
// the Studio served as the site has it (tools/make_pages.py): studio/ with its modules, sets/ beside it
const site = path.join(tmp, "site"), sdir = path.join(site, "studio"), rdir = path.join(site, "sets");
fs.mkdirSync(sdir, { recursive: true }); fs.mkdirSync(rdir, { recursive: true });
fs.copyFileSync("web/bln_studio.html", path.join(sdir, "index.html")); fs.copyFileSync("web/bln1.css", path.join(site, "bln1.css"));
for (const f of ["studio_model.js", "studio_panel.js", "bln1sets.js", "bln1container.js", "bln1cuetables.js", "bln1makeset.js"]) fs.copyFileSync(path.join("web", f), path.join(sdir, f));
for (const o of JSON.parse(fs.readFileSync("sets/sets.json", "utf8"))) fs.copyFileSync(path.join("sets", o.file), path.join(rdir, o.file));
fs.copyFileSync("sets/sets.json", path.join(rdir, "sets.json"));
if (fs.existsSync("build/emu/amb.wasm")) {
  fs.mkdirSync(path.join(site, "emu", "dev"), { recursive: true });
  for (const f of ["amb.wasm", "worklet.js"]) fs.copyFileSync(path.join("build/emu", f), path.join(site, "emu", "dev", f));
}
const server = spawn("python3", ["-m", "http.server", String(HTTP), "--bind", "127.0.0.1"], { cwd: site, stdio: "ignore" });
const profile = path.join(tmp, "profile");
const browser = spawn(chrome, ["--headless=new", "--autoplay-policy=no-user-gesture-required", `--remote-debugging-port=${CDP}`, `--user-data-dir=${profile}`,
  "--no-sandbox", "--no-first-run", "--no-default-browser-check", "--hide-scrollbars", "about:blank"], { stdio: "ignore" });
let link = null;
const done = async (code) => {
  const gone = new Promise((r) => browser.once("exit", r));
  browser.kill();
  server.kill();
  if (link) await link.close();
  await Promise.race([gone, sleep(5000)]);
  try { fs.rmSync(tmp, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 }); } catch {}
  process.exit(code);
};
setTimeout(() => { console.log("  FAIL timed out"); done(1); }, 300000);

let ws, seq = 0;
const pending = new Map();
function cdp(method, params = {}) {
  const id = ++seq;
  ws.send(JSON.stringify({ id, method, params }));
  return new Promise((res, rej) => pending.set(id, { res, rej }));
}
async function js(expr) {
  const r = await cdp("Runtime.evaluate", { expression: expr, awaitPromise: true, returnByValue: true });
  if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
  return r.result.value;
}
async function until(expr, ms = 15000) {
  for (const t0 = Date.now(); Date.now() - t0 < ms; await sleep(100))
    if (await js(expr)) return true;
  return false;
}
async function shot(name) {                      /* the whole page (its height), 1400 px wide */
  if (!shots) return;
  const h = await js("Math.ceil(document.documentElement.scrollHeight)");
  const r = await cdp("Page.captureScreenshot", { format: "png", captureBeyondViewport: true,
    clip: { x: 0, y: 0, width: 1400, height: h, scale: 1 } });
  fs.mkdirSync(shots, { recursive: true });
  fs.writeFileSync(path.join(shots, name), Buffer.from(r.data, "base64"));
}
async function shotEl(name, id) {               /* (step 7b) one part of the page: its box */
  if (!shots) return;
  const b = await js(`(() => { const r = document.getElementById(${JSON.stringify(id)}).getBoundingClientRect();
    return [r.left + scrollX, r.top + scrollY, r.width, r.height]; })()`);
  const r = await cdp("Page.captureScreenshot", { format: "png", captureBeyondViewport: true,
    clip: { x: Math.max(0, b[0] - 8), y: Math.max(0, b[1] - 8), width: Math.min(640, b[2] + 16), height: b[3] + 16, scale: 1 } });
  fs.mkdirSync(shots, { recursive: true });
  fs.writeFileSync(path.join(shots, name), Buffer.from(r.data, "base64"));
}
const same = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);
const txt = (id) => js(`document.getElementById(${JSON.stringify(id)}).textContent`);

// the fake Web MIDI: one port, "FM-1"; what the page sends goes to __sx (a binding: to the simulator), __in(bytes) is
// MIDI in from it
const FAKE = `(() => {
  const ls = new Set();
  const input = { id: "in", name: "FM-1", state: "connected", open: async () => {},
                  addEventListener: (t, f) => ls.add(f), removeEventListener: (t, f) => ls.delete(f) };
  const output = { id: "out", name: "FM-1", state: "connected", open: async () => {},
                   send: (b) => window.__sx(Array.from(b).join(" ")) };
  navigator.requestMIDIAccess = async (o) => ({ sysex: !!(o && o.sysex), inputs: new Map([["in", input]]),
                                                outputs: new Map([["out", output]]), onstatechange: null });
  window.__in = (b) => { const ev = { data: new Uint8Array(b), target: input }; ls.forEach((f) => f(ev)); };
})();`;

try {
  link = new HostLink("wait 900\n", tmp, (f) => { if (ws) cdp("Runtime.evaluate", { expression: `window.__in([${f.join(",")}])` }); });
  await link.ready;
  let target;
  for (let i = 0; i < 50 && !target; i++) {
    await sleep(200);
    try { target = await (await fetch(`http://127.0.0.1:${CDP}/json/new?about:blank`, { method: "PUT" })).json(); } catch {}
  }
  ws = new WebSocket(target.webSocketDebuggerUrl);
  await new Promise((r) => ws.addEventListener("open", r));
  ws.addEventListener("message", (e) => {
    const m = JSON.parse(e.data);
    if (m.id && pending.has(m.id)) { (m.error ? pending.get(m.id).rej : pending.get(m.id).res)(m.error || m.result); pending.delete(m.id); }
    else if (m.method === "Runtime.bindingCalled" && m.params.name === "__sx")
      link.send(m.params.payload.split(" ").map(Number));
  });
  await cdp("Page.enable");
  await cdp("Runtime.enable");
  await cdp("Runtime.addBinding", { name: "__sx" });
  await cdp("Emulation.setDeviceMetricsOverride", { width: 1400, height: 950, deviceScaleFactor: 1, mobile: false });
  await cdp("Page.addScriptToEvaluateOnNewDocument", { source: FAKE });
  await cdp("Page.navigate", { url: `http://127.0.0.1:${HTTP}/studio/index.html` });
  check(await until(`!!(window.studio && window.studio.st.set)`), "the Studio opens a set");
  await js(`document.getElementById("dev-connect").click()`);
  check(await until(`!document.getElementById("live").disabled`), "Connect: the FM-1 answers");
  const emu = fs.existsSync("build/emu/amb.wasm");
  const fm = async (...l) => { for (const x of l) await link.cmd(x); await sleep(250); };
  const page = () => js("studio.st.pn.page + (studio.st.pn.strip ? ' / ' + studio.st.pn.strip : '') + (studio.st.pn.step >= 0 ? ' / step ' + (studio.st.pn.step + 1) : '')");
  const is = async (want, what, ms = 4000) => { const ok = await until(`(${want})`, ms); check(ok, what); if (!ok) console.log("    page " + await page()); return ok; };
  const P = (name) => js(`studio.M.T.params.findIndex((q) => q.name === ${JSON.stringify(name)})`);
  await is("studio.mir.last", "the FM-1 is mirrored as soon as it's connected");
  await is("studio.st.pn.page === 'Form'", "its page shown");

  for (const [b, want] of [["ENV", "Chord"], ["ARP", "Pings"], ["ARP", "Pings voice"], ["SAVE", "Noise"], ["FX", "Dub"], ["LFO", "Bass"], ["SEQ", "Drums"], ["EDIT", "Chords"], ["GLO", "Set"], ["SEL", "Arrangement"], ["HOME", "Form"]]) {
    await fm(`tap ${b}`);
    await is(`studio.st.pn.page === ${JSON.stringify(want)}`, `${b}: ${want}`);
  }
  const vary = await P("Vary");
  const other = await js(`studio.st.set.pieces[studio.st.piece].par[${await P("Motion")}]`);
  await fm("turn K2 6 60");
  const v = await js(`studio.mir.last && studio.st.set.pieces[studio.st.piece].par[${vary}]`);
  check(await link.cmd(`expect par${vary} ${v}`) && !link.log.some((l) => /FAIL/.test(l)), `KNOB 2 on Form: Vary ${v}, as on the FM-1`);
  check(await js(`studio.st.set.pieces[studio.st.piece].par[${await P("Motion")}]`) === other, "what wasn't touched stays the set's own");
  await fm("tap SEQ", "tap SEQ", "tap SEQ"); if (await page() !== "Pattern") await fm("tap SEQ");
  await fm("key w4 down", "wait 500"); await is("studio.st.pn.page === 'Pattern' && studio.st.pn.step === 4", "a step's key held: its own knobs");
  await shot("studio_mirror_step.png");
  await fm("key w4 up"); await is("studio.st.pn.step === -1", "and let go");
  await fm("tap SEL", "key w0 down", "wait 500"); await is("studio.st.pn.strip === 'Chord strip'", "SEL, the chord's key held: its strip");
  check(await js(`document.querySelectorAll(".fkey.fm").length`) === 1, "the key shows as down");
  await shot("studio_mirror_strip.png");
  await fm("key w0 up"); await is("studio.st.pn.strip === ''", "and let go");
  if (await js("studio.mir.last.playing")) await fm("tap PLAY");
  await sleep(1000); if (await js("!!studio.st.emuMirror || studio.mir.last.playing")) console.log("    (still playing)");
  const song = await js("studio.st.piece");
  await fm("turn PRESET 1"); await is(`studio.st.piece !== ${song} && studio.st.piece === studio.mir.last.piece`, "PRESETS: the song");
  await fm("press GLO", "wait 700", "release GLO"); await is(`!studio.st.dirty && studio.st.lib.length > 0`, "GLO held: the set saved in the library");
  if (emu) {
    await fm("tap HOME", "tap SEL", "wait 100");
    await fm("tap PLAY"); await is("studio.mir.last.playing", "PLAY on the FM-1");
    await is(`document.getElementById("play").getAttribute("aria-label") === "Stop"`, "the Studio plays too", 20000);
    check(await js("studio.st.emuMirror"), "its emulator takes the mirror");
    const lit = (k) => `(studio.st.emuKeys >>> ${k} & 1)`;
    await is(lit(9), "the desk: the kick's key lit"); await fm("tapkey w5"); await is(`!${lit(9)} || studio.mir.last.mutes`, "white 6: a part muted on the FM-1");
    const mk = await js("studio.mir.last.mutes"); check(mk > 0, `the FM-1's mutes (${mk})`);
    await is(`((studio.st.emuKeys ^ studio.mir.last.litKeys) & ((1<<0)|(1<<4)|(1<<6)|(1<<7)|(1<<9)|(1<<11))) === 0`, "the emulator's parts lit as the FM-1's");
    await fm("tapkey w5"); await is(`((studio.st.emuKeys ^ studio.mir.last.litKeys) & 0xAD1) === 0 && !studio.mir.last.mutes`, "and back");
    await fm("tap REC"); await is("studio.st.emuRec === 1", "REC: dub hold there too"); await fm("tap REC"); await is("studio.st.emuRec === 0", "and off");
    await fm("tap SEL"); await is("studio.st.pn.page === 'Play' && studio.st.emuView === 'Play'", "SEL again: the Play page, the emulator's too");
    await js(`(() => { window.__k = []; const p = studio.M; })()`);
    await fm("key 12 down"); check(await js("studio.mir.held.has(12)"), "a key played on the FM-1 goes down in the emulator"); await fm("key 12 up"); check(await js("!studio.mir.held.has(12)"), "and up");
    await fm("turn K2 5 60"); await is("studio.st.pn.v.cut !== 60 && studio.synth.known.cut === studio.st.pn.v.cut", "KNOB 2: the synth's Cutoff, the emulator's as the FM-1's");
    await shot("studio_mirror_play.png");
    await fm("tap PLAY"); await is(`document.getElementById("play").getAttribute("aria-label") === "Play"`, "PLAY: both stop");
  } else console.log("  --   no build/emu/amb.wasm: the emulator's side not tried");
  await js(`document.getElementById("pn-remote").click()`); await sleep(300);
  await fm("tap ENV"); check(await page() !== "Chord", "Mirror off: the FM-1's buttons are its own");
} catch (e) { console.log("  FAIL " + (e.stack || e)); fails++; }
console.log(fails ? `studio_mirror_browser: ${fails} failed` : "studio_mirror_browser: all ok");
await done(fails ? 1 : 0);
