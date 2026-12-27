// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, Ugo 2026-12-27) the FM-1 as BLN Web Studio's controls, end to end: the Studio page in a headless Chrome, its Web
// MIDI a fake "FM-1" wired to the host simulator. What's pressed and turned on the simulator is done by the page's emulator
// and kept in its set: pages, knobs, song, strips, steps, saving, PLAY, the mutes, dub hold, the synth's keys; nothing
// changes on the simulator. Needs the emulator (build/emu/amb.wasm: web/emu/build.sh); without it, skipped.
//   node tests/host/studio_dongle_browser_test.mjs [chrome] [SHOTDIR]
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

if (!fs.existsSync("build/emu/amb.wasm")) { console.log("  --   no build/emu/amb.wasm (web/emu/build.sh): skipped"); process.exit(0); }

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-mirror-"));
// the Studio served as the site has it (tools/make_pages.py): studio/ with its modules, sets/ beside it
const site = path.join(tmp, "site"), sdir = path.join(site, "studio"), rdir = path.join(site, "sets");
fs.mkdirSync(sdir, { recursive: true }); fs.mkdirSync(rdir, { recursive: true });
fs.copyFileSync("web/bln_studio.html", path.join(sdir, "index.html")); fs.copyFileSync("web/bln1.css", path.join(site, "bln1.css"));
for (const f of ["studio_model.js", "studio_panel.js", "bln1sets.js", "bln1container.js", "bln1cuetables.js", "bln1makeset.js"]) fs.copyFileSync(path.join("web", f), path.join(sdir, f));
for (const o of JSON.parse(fs.readFileSync("sets/sets.json", "utf8"))) fs.copyFileSync(path.join("sets", o.file), path.join(rdir, o.file));
fs.copyFileSync("sets/sets.json", path.join(rdir, "sets.json"));
fs.mkdirSync(path.join(site, "emu", "dev"), { recursive: true });
for (const f of ["amb.wasm", "worklet.js"]) fs.copyFileSync(path.join("build/emu", f), path.join(site, "emu", "dev", f));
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
  const fm = async (...l) => { for (const x of l) await link.cmd(x); await sleep(250); };
  const page = () => js("studio.st.pn.page + (studio.st.pn.strip ? ' / ' + studio.st.pn.strip : '') + (studio.st.pn.step >= 0 ? ' / step ' + (studio.st.pn.step + 1) : '')");
  const is = async (want, what, ms = 4000) => { const ok = await until(`(${want})`, ms); check(ok, what); if (!ok) console.log("    page " + await page()); return ok; };
  const P = (name) => js(`studio.M.T.params.findIndex((q) => q.name === ${JSON.stringify(name)})`);
  const par = async (name) => `studio.st.set.pieces[studio.st.piece].par[${await P(name)}]`;
  // (a line is echoed as it starts: the next one's echo says it is done)
  const own = async (what, v) => { const n = link.log.length; await link.cmd(`expect ${what} ${v}`); await link.cmd("wait 1"); return !link.log.slice(n).some((l) => /FAIL/.test(l)); };
  const dump = async (n) => { const f = path.join(tmp, n); await link.cmd(`pardump ${f}`); await link.cmd("wait 1"); return fs.readFileSync(f, "utf8"); };
  const button = `document.getElementById("play").getAttribute("aria-label")`;
  await is("studio.dg.on && studio.mir.last", "connected: the FM-1 controls the Studio, its BLN-1 on", 20000);
  const before = await dump("before"), view = (await own("view", 0)) ? 0 : -1;
  check(await own("playing", 0), "the FM-1 is stopped");
  await is(`${button} === "Play"`, "the Studio waits for PLAY");

  for (const [b, want] of [["ENV", "Chord"], ["ARP", "Pings"], ["ARP", "Pings voice"], ["SAVE", "Noise"], ["FX", "Dub"], ["LFO", "Bass"], ["SEQ", "Drums"], ["EDIT", "Chords"], ["GLO", "Set"], ["SEL", "Arrangement"], ["HOME", "Form"]]) {
    await fm(`tap ${b}`);
    await is(`studio.st.pn.page === ${JSON.stringify(want)}`, `${b}: ${want}`);
  }
  await fm("press ENV"); await is(`[...document.querySelectorAll("#panel .press")].map((e) => e.dataset.pad).join() === "ENV"`, "a button held on the FM-1: lit here, alone"); await shot("studio_dongle_press.png");
  await fm("release ENV"); await is(`!document.querySelector("#panel .press")`, "and let go"); await fm("tap HOME");
  await link.cmd("tap OCT+"); await is(`document.querySelector('#panel [data-pad="OCT+"]').classList.contains("press")`, "a tap: lit long enough to see"); await fm("tap OCT-");
  await link.cmd("turn K3 1"); await is(`document.getElementById("pn-knobs").children[2].classList.contains("turn")`, "a knob turned: lit"); await is(`!document.querySelector("#panel .turn")`, "and dark again");
  await link.cmd("turn K3 -1"); await sleep(300);
  const vary = await par("Vary"), motion = await par("Motion"), v0 = await js(vary), other = await js(motion);
  await fm("turn K2 6 60"); await is(`${vary} > ${v0}`, "KNOB 2 on Form: Vary, in the set");
  const v1 = await js(vary);
  await sleep(700); check(await js(vary) === v1 && await js(motion) === other, "it stays; what wasn't touched too");
  await fm("turn K2 -6 60"); await is(`${vary} < ${v1}`, "and back down");
  await js(`[...document.querySelectorAll("#pn-pads [data-pad]")].find((e) => e.dataset.pad === "ENV").click()`); await sleep(400);
  const knob = (k) => js(`studio.st.pn.dials[${k}].getAttribute("aria-valuenow")`), c0 = await knob(0), all0 = await js("JSON.stringify(studio.st.set.pieces[studio.st.piece].par)");
  await fm("turn K1 -4 60"); await is(`studio.st.pn.page === "Chord" && studio.st.pn.dials[0].getAttribute("aria-valuenow") !== "${c0}" && JSON.stringify(studio.st.set.pieces[studio.st.piece].par) !== ${JSON.stringify(all0)}`, "a page chosen with the mouse: the FM-1's knobs are that page's");
  await fm("tap SEQ", "tap SEQ", "tap SEQ"); if (await page() !== "Pattern") await fm("tap SEQ");
  const steps = await js(`JSON.stringify(studio.st.set.pieces[studio.st.piece].par)`);
  await fm("tapkey w5"); await is(`JSON.stringify(studio.st.set.pieces[studio.st.piece].par) !== ${JSON.stringify(steps)}`, "a white key on Pattern: a step, in the set"); await fm("tapkey w5");
  await fm("key w4 down", "wait 100"); await is("studio.st.pn.page === 'Pattern' && studio.st.pn.step === 4", "a step's key held: its own knobs");
  await fm("key w4 up"); await is("studio.st.pn.step === -1", "and let go");
  await fm("tap SEL", "key w0 down", "wait 100"); await is("studio.st.pn.strip === 'Chord strip'", "SEL, the chord's key held: its strip");
  check(await js(`document.querySelectorAll(".fkey.press").length`) === 1, "the key shows as down");
  await shot("studio_dongle_strip.png");
  await fm("key w0 up"); await is("studio.st.pn.strip === ''", "and let go");
  // held long enough to open its knobs, a key goes dark again (2026-12-27: Noise stayed lit): from the FM-1, then with the
  // mouse let go over the key and beside it
  const dark = `!document.querySelector("#panel .fkey.press, #panel .fkey.down") && !studio.dg.keys`, stuck = [];
  for (const k of ["w0", "w1", "w2", "w3", "w4", "w5", "w6", "w7", "b8"]) {
    await link.cmd(`key ${k} down`); const lit = await until(`document.querySelectorAll("#panel .fkey.press").length === 1 && studio.st.pn.strip`, 2000);
    await link.cmd(`key ${k} up`); if (!lit || !(await until(dark, 1500))) stuck.push(k);
  }
  check(!stuck.length, `keys held on the FM-1: lit, then dark${stuck.length ? "; not: " + stuck.join(" ") : ""}`);
  for (const beside of [0, 200]) {
    const [x, y] = await js(`(() => { const r = document.querySelectorAll("#pn-keys .wh .fkey")[6].getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; })()`);
    const ev = (type, dx, buttons) => cdp("Input.dispatchMouseEvent", { type, x: x + dx, y, button: "left", buttons, clickCount: 1 });
    await ev("mousePressed", 0, 1); await sleep(700); if (beside) await ev("mouseMoved", beside, 1); await ev("mouseReleased", beside, 0);
    await is(`${dark} && studio.st.pn.strip === "Noise strip"`, `Noise held with the mouse, let go ${beside ? "beside" : "over"} it: dark, its knobs stay`, 1500);
    await js(`document.querySelector("#pn-pager .held").click()`); await sleep(200);
  }
  const song = await js("studio.st.piece");
  await fm("turn PRESET 1"); await is(`studio.st.piece !== ${song}`, "PRESETS: the song", 8000);
  await sleep(1200); check(await js(`studio.st.piece === studio.mir.last.piece`), "the emulator on it too");
  await fm("press GLO"); await sleep(800); await fm("release GLO"); await is(`!studio.st.dirty && studio.st.lib.length > 0`, "GLO held: the set saved in the library");

  await fm("tap HOME", "tap SEL"); await is("studio.st.pn.page === 'Arrangement'", "the desk");
  await fm("tap PLAY"); await is(`${button} === "Stop"`, "PLAY: the Studio plays"); check(await own("playing", 0), "the FM-1 does not");
  await fm("tapkey w5"); await is("studio.mir.last.mutes !== 0", "white 6: a part muted"); check(await own("mutes", 0), "not on the FM-1"); await fm("tapkey w5"); await is("!studio.mir.last.mutes", "and back");
  await fm("tap REC"); await is("studio.st.emuRec === 1", "REC: dub hold"); await fm("tap REC"); await is("studio.st.emuRec === 0", "and off");
  const bpm = await par("Tempo"), t0 = await js(bpm);
  await fm("tap OCT+"); await is(`${bpm} === ${t0} + 1`, "OCT+: the tempo");
  await fm("tap SEL"); await is("studio.st.pn.page === 'Play'", "SEL again: the Play page");
  await fm("key 12 down"); check(await js("!!(studio.dg.keys >>> 12 & 1)"), "a key played on the FM-1 is down here"); await fm("key 12 up"); await is("!studio.dg.keys", "and up");
  await fm("turn K2 5 60"); await is("studio.st.pn.v.cut !== 60 && studio.synth.known.cut === studio.st.pn.v.cut", "KNOB 2: the synth's Cutoff");
  // an instrument's window: the keys play it and are written with REC, KNOB 1-4 are its own
  await js(`document.querySelectorAll(".lrow.trk")[3].querySelector(".open").click()`);
  await is(`document.getElementById("rack-inst").open && document.getElementById("in-title").textContent === "BASS"`, "the Bass's window opens");
  await fm("key 15 down"); await is(`document.getElementById("in-last").textContent === "b3"`, "an FM-1 key shows in it"); check(await js("!studio.dg.keys"), "and is not the synth's meanwhile"); await fm("key 15 up");
  const d0 = await js(`document.querySelector("#in-knobs .dial").getAttribute("aria-valuenow")`);
  await fm("turn K1 -3"); await is(`document.querySelector("#in-knobs .dial").getAttribute("aria-valuenow") !== "${d0}"`, "KNOB 1: the window's first");
  await js(`document.getElementById("in-rec").click()`); const n0 = await js("JSON.stringify(studio.st.set.pieces[studio.st.piece].par)");
  await fm("key 12 down", "key 12 up"); await is(`JSON.stringify(studio.st.set.pieces[studio.st.piece].par) !== ${JSON.stringify(n0)}`, "REC: the key written");
  await js(`document.getElementById("rack-inst").close()`);
  await fm("master 4096"); await is("studio.st.pn.master === 64", "MASTER: the volume");
  await shot("studio_dongle_play.png");
  await fm("tap PLAY"); await is(`${button} === "Play"`, "PLAY: stopped"); await sleep(1500); check(await js(button) === "Play", "and stays so");

  check(await dump("after") === before && await own("piece", 0) && await own("dirty", 0), "nothing changed on the FM-1");
  await js(`document.getElementById("pn-remote").click()`); await sleep(400);
  const at = await page(); await fm("tap ENV"); check(await page() === at && await own("view", 1), "switched off: the FM-1's buttons are its own"); if (view === 0) await fm("tap HOME");
  await js(`document.getElementById("pn-remote").click()`); await is("studio.dg.on && studio.mir.last", "on again");
  await js(`document.getElementById("live").click()`); await is("studio.st.live && !studio.dg.on", "Live: the FM-1 is the sound, not the controls");
} catch (e) { console.log("  FAIL " + (e.stack || e)); fails++; }
console.log(fails ? `studio_dongle_browser: ${fails} failed` : "studio_dongle_browser: all ok");
await done(fails ? 1 : 0);
