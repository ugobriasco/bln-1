// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, Ugo 2026-12-16) BLN Web Studio's instrument windows with an FM-1: the Studio page in a headless Chrome, its Web MIDI
// a fake "FM-1" wired to the host simulator (as studio_live_browser_test.mjs). The bass's window open: the FM-1's keys
// play the bass and reach the window (the last note, the playhead from the FM-1's sixteenth); REC on: what the FM-1's
// keys play is written into the bar, on the lane as written (orange) steps; the window closed: the keys are BLN-1's again.
//   node tests/host/studio_inst_browser_test.mjs [chrome] [SHOTDIR]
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

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-inst-"));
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
  const bass = () => js(`Array.from({ length: 16 }, (_, s) => studio.M.noteStep(studio.st.set.pieces[studio.st.piece], "Bass", s))`);
  const was = await bass();
  check(was.every((b) => !b), "the bass: no written notes to start with");

  // (the FM-1 as itself, not the Studio's controls, which stopped it: studio_dongle_browser_test.mjs has those)
  await until("!studio.st.polling || studio.dg.on", 3000);
  if (await js("studio.st.pn.remote")) await js(`document.getElementById("pn-remote").click()`);
  await until("!studio.dg.on"); await sleep(300); await link.cmd("tap PLAY"); await link.cmd("wait 200");
  // the bass's window: the FM-1's keys play it and reach the window
  await js(`document.querySelectorAll(".lrow.trk")[3].querySelector(".open").click()`);
  check(await until(`document.getElementById("rack-inst").open && document.getElementById("in-title").textContent === "BASS"`), "the Bass's window opens");
  await link.cmd("expect playing 1");
  check(await until(`studio.st.ph.step >= 0 && studio.st.fmStep < 16`, 3000), `its playhead follows the FM-1's sixteenth (${await js("studio.st.fmStep")})`);
  await link.cmd("expect notecount2 -1");
  await link.cmd("key 16 down"); await link.cmd("wait 80"); await link.cmd("key 16 up");
  check(await until(`document.getElementById("in-last").textContent === "3"`, 3000), "an FM-1 key (A4, +3) shows in the window");
  check(await until(`studio.st.lastNote === "3"`, 100) && (await bass()).every((b) => !b), "REC off: nothing written");

  // REC: the FM-1's keys write the bar
  await js(`document.getElementById("in-rec").click()`);
  await link.cmd("key 12 down"); await link.cmd("wait 300"); await link.cmd("key 12 up");
  await link.cmd("wait 200");
  await link.cmd("key 19 down"); await link.cmd("wait 60"); await link.cmd("key 19 up");
  await sleep(600);
  const got = await bass(), on = got.filter((b) => b && b !== 0x7f).map((b) => (b & 0x7f) - 64);
  check(on.includes(0) && on.includes(7), `REC: the FM-1's keys written as notes (${got.join(" ")})`);
  check(got.includes(0x7f), "the root held a while: its holds written too");
  await js(`document.getElementById("in-rec").click()`);
  check(await js(`document.querySelectorAll("[aria-label^='Bass, step'].s1, [aria-label^='Bass, step'].s2").length`) >= 2, "the lane shows them as written steps");
  await shot("studio_inst_bass.png");

  // closed: the keys are BLN-1's again
  await js(`document.querySelector("#rack-inst [data-close]").click()`);
  await sleep(1500);
  await js(`studio.st.lastNote = "-"`);
  await link.cmd("key 14 down"); await link.cmd("wait 60"); await link.cmd("key 14 up");
  await sleep(500);
  check(await js(`studio.st.lastNote === "-"`), "the window closed: the FM-1's keys no longer reach it");
} catch (e) { console.log("  FAIL " + (e.stack || e)); fails++; }
console.log(fails ? `studio_inst_browser: ${fails} failed` : "studio_inst_browser: all ok");
await done(fails ? 1 : 0);
