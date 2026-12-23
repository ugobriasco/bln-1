// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, 2026-12-15) BLN Web Studio's Live (setwire.c's PARAM) end to end: the Studio page in a headless Chrome, its Web MIDI
// a fake "FM-1" wired to the host simulator's set protocol (tests/host/hostlink.mjs, as sets_browser_test.mjs). Connect:
// Live offered (HELLO's PARAM bit) and the heartbeat puts BLN-1 STUDIO on the screen; Live on: the open piece's values
// reach the piece playing; an edit after that (a level, a sound key's knob) follows; Live off: edits stay in the Studio.
//   node tests/host/studio_live_browser_test.mjs [chrome] [SHOTDIR]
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

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-live-"));
// the Studio served as the site has it (tools/make_pages.py): studio/ with its modules, sets/ beside it
const site = path.join(tmp, "site"), sdir = path.join(site, "studio"), rdir = path.join(site, "sets");
fs.mkdirSync(sdir, { recursive: true }); fs.mkdirSync(rdir, { recursive: true });
fs.copyFileSync("web/bln_studio.html", path.join(sdir, "index.html"));
for (const f of ["studio_model.js", "studio_panel.js", "bln1sets.js", "bln1container.js", "bln1cuetables.js", "bln1makeset.js"]) fs.copyFileSync(path.join("web", f), path.join(sdir, f));
for (const o of JSON.parse(fs.readFileSync("sets/sets.json", "utf8"))) fs.copyFileSync(path.join("sets", o.file), path.join(rdir, o.file));
fs.copyFileSync("sets/sets.json", path.join(rdir, "sets.json"));
const server = spawn("python3", ["-m", "http.server", String(HTTP), "--bind", "127.0.0.1"], { cwd: site, stdio: "ignore" });
const profile = path.join(tmp, "profile");
const browser = spawn(chrome, ["--headless=new", `--remote-debugging-port=${CDP}`, `--user-data-dir=${profile}`,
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
async function shot(name) {                      /* the whole page (its height), 640 px wide */
  if (!shots) return;
  const h = await js("Math.ceil(document.documentElement.scrollHeight)");
  const r = await cdp("Page.captureScreenshot", { format: "png", captureBeyondViewport: true,
    clip: { x: 0, y: 0, width: 640, height: h, scale: 1 } });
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
  link = new HostLink("wait 600\ntap PLAY\nwait 300\n", tmp, (f) => { if (ws) cdp("Runtime.evaluate", { expression: `window.__in([${f.join(",")}])` }); });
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
  await cdp("Emulation.setDeviceMetricsOverride", { width: 1280, height: 800, deviceScaleFactor: 1, mobile: false });
  await cdp("Page.addScriptToEvaluateOnNewDocument", { source: FAKE });
  await cdp("Page.navigate", { url: `http://127.0.0.1:${HTTP}/studio/index.html` });
  check(await until(`!!(window.studio && window.studio.st.set)`), "the Studio opens a set");
  check(await js(`document.getElementById("live").disabled`), "Live: off until an FM-1 that takes it is connected");

  // the device side: a script line's FAIL lines (expect) since the mark (the next line's echo flushes them)
  const expectOk = async (line) => { const n = link.log.length; await link.cmd(line); await link.cmd("wait 1"); return !link.log.slice(n).some((l) => /FAIL/.test(l)); };
  const parOf = (i) => js(`studio.st.set.pieces[studio.st.piece].par[${i}]`);

  await js(`document.getElementById("dev-connect").click()`);
  const offered = await until(`!document.getElementById("live").disabled`);
  check(offered, "Connect: Live offered (HELLO says PARAM)");
  if (!offered) console.log("    " + await txt("dev-text") + " | " + await txt("msg") + " | " + JSON.stringify(await js(`studio.st.dev && studio.st.dev.info`)));
  await sleep(1500);
  check(await expectOk("expect studio 1"), "the heartbeat: BLN-1 STUDIO on the FM-1's screen");
  await shot("studio_live_0_connected.png");

  // Live on: the open piece's values go to the piece playing (the device's own differ before: a level made odd here)
  const LV = 32;                                   // (a level param: changed in the Studio before Live)
  const v0 = await parOf(LV), v1 = v0 > 50 ? v0 - 13 : v0 + 13;
  await js(`studio.M.setPar(studio.st.set.pieces[studio.st.piece], ${LV}, ${v1})`);
  await js(`document.getElementById("live").click()`);
  check(await js(`document.getElementById("live").getAttribute("aria-pressed") === "true"`), "Live: on");
  await sleep(1500);
  const all = await js(`Array.from(studio.st.set.pieces[studio.st.piece].par.slice(0, 40))`);
  let same = 0;
  for (let i = 0; i < all.length; i++) if (await expectOk(`expect par${i} ${all[i]}`)) same++;
  check(same === all.length, `Live on: the piece playing takes the open piece (${same}/${all.length} of the first values)`);
  check(await expectOk(`expect par${LV} ${v1}`), "the level changed in the Studio is on the FM-1");

  // an edit while Live: it follows; a sound key's knob too
  await js(`studio.M.setPar(studio.st.set.pieces[studio.st.piece], ${LV}, ${v0})`);
  await sleep(600);
  check(await expectOk(`expect par${LV} ${v0}`), "an edit while Live is on reaches the FM-1");
  const sk = await js(`(() => { const s = studio.st.set; if (!s.glob) return null; const v = studio.M.sirenKnob(s, 1, 3); studio.M.setSirenKnob(s, 1, 3, v > 10 ? v - 7 : v + 7); return studio.M.sirenKnob(s, 1, 3); })()`);
  if (sk !== null) { await sleep(600); check(await expectOk(`expect sirk${4 + 3} ${sk}`), `a sound key's knob (U1 Echo ${sk}) reaches the FM-1`); }

  // Live off: edits stay in the Studio
  await js(`document.getElementById("live").click()`);
  await js(`studio.M.setPar(studio.st.set.pieces[studio.st.piece], ${LV}, ${v1})`);
  await sleep(600);
  check(await expectOk(`expect par${LV} ${v0}`), "Live off: the FM-1 keeps what it has");
  await shot("studio_live_1_on.png");
} catch (e) { console.log("  FAIL " + (e.stack || e)); fails++; }
console.log(fails ? `studio_live_browser: ${fails} failed` : "studio_live_browser: all ok");
await done(fails ? 1 : 0);
