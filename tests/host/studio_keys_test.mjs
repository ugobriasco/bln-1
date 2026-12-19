// SPDX-License-Identifier: GPL-3.0-only
// (BLN-1, Ugo 2026-12-16) BLN Web Studio's instrument window: REMOTE with an instrument (setwire.c) makes the FM-1's keys
// play it (amb.c's audition: the bass held while the key is), not BLN-1's pages, and its answer carries the keys for
// the window's REC (key + 0x80 pressed, the sixteenth playing or 0x80 stopped). Without the instrument: the keys as ever.
//   node tests/host/studio_keys_test.mjs
import fs from "fs";
import os from "os";
import path from "path";
import { HostLink, HOST } from "./hostlink.mjs";
import * as X from "../../web/bln1sets.js";

let fails = 0;
const check = (ok, what) => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}`); if (!ok) fails++; };
if (!fs.existsSync(HOST)) { console.log("no build/host/amb_host: run host/build_host.sh"); process.exit(1); }
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), "studio-keys-"));
const link = new HostLink("wait 1500\n", tmp);
await link.ready;
let seq = 0;
async function ask(cmd, body) {
  link.drain();
  link.send(X.sxFrame(cmd, ++seq, body));
  for (let i = 0; i < 20; i++) {
    const f = X.sxParse(await link.read(2000));
    if (f && f.seq === (seq & 0x7f)) return f;
  }
  return null;
}
// the host's "expect" lines: a FAIL is printed before the next command's echo
async function expect(what, val) { link.log.length = 0; await link.cmd(`expect ${what} ${val}`); await link.cmd("wait 1"); return !link.log.some((l) => /FAIL/.test(l)); }

const hello = await ask(X.HELLO, []);
check(hello && (hello.body[15] & 4), "HELLO says REMOTE takes an instrument (byte 15 bit 2)");

let a = await ask(0x40, [1, 3]);                     // the bass window open
check(a && a.body.length === 6 && a.body[4] === 0 && a.body[5] < 16, "REMOTE with the bass: the knobs, no keys yet, the sixteenth playing");
await link.cmd("expect notecount2 0");
await link.cmd("key 12 down");                        // F4: the root
await link.cmd("wait 50");
check(await expect("notecount2", 1), "F4 pressed: the bass plays a note");
await link.cmd("key 12 up");
await link.cmd("key 15 down");                        // +3
await link.cmd("wait 30");
await link.cmd("key 15 up");
a = await ask(0x40, [1, 3]);
const ev = a ? Array.from(a.body.slice(5, 5 + 2 * a.body[4])) : [];
check(a && a.body[4] === 4, `REMOTE answers the four key events (${a && a.body[4]})`);
check(ev[0] === (12 | 0x80) && ev[1] < 16 && ev[2] === 12 && ev[4] === (15 | 0x80) && ev[6] === 15 && ev[5] < 16,
  `the keys in order, pressed and let go, each with the sixteenth playing (${ev.join(" ")})`);

// stopped: 0x80 for the sixteenth (the host starts playing)
await link.cmd("expect playing 1");
await link.cmd("tap PLAY");
await link.cmd("wait 1200");
await ask(0x40, [1, 2]);                              // the pings window
await link.cmd("expect notecount1 0");
await link.cmd("key 19 down");
await link.cmd("wait 20");
await link.cmd("key 19 up");
check(await expect("notecount1", 1), "stopped, the pings window: the key plays a ping");
a = await ask(0x40, [1, 2]);
check(a && a.body[4] === 2 && a.body[5] === (19 | 0x80) && a.body[6] === 0x80, `stopped: no sixteenth (${a && a.body[6]})`);

// stopped, the bass: it sounds while the key is held, fades when let go (the scope's peak)
async function peak() { link.log.length = 0; await link.cmd("expect scopepk -1"); await link.cmd("wait 1"); const l = link.log.find((x) => /scopepk/.test(x)); return l ? +l.split("got ")[1] : -1; }
await ask(0x40, [1, 3]);
await link.cmd("wait 600");
const quiet = await peak();
await link.cmd("key 12 down");
await link.cmd("wait 300");
const held = await peak();
await ask(0x40, [1, 3]);
await link.cmd("key 12 up");
await link.cmd("wait 700");
const gone = await peak();
check(quiet < 300 && held > 1000 && gone < 100, `stopped: the bass held while the key is (${quiet}, ${held}, ${gone})`);

// the window closed (instrument 0): the keys are BLN-1's again, nothing reported
await ask(0x40, [1, 0]);
await link.cmd("key 12 down");
await link.cmd("wait 20");
await link.cmd("key 12 up");
a = await ask(0x40, [1, 0]);
check(a && a.body[4] === 0, "instrument 0: no keys reported");
await ask(0x40, [0]);
await link.close();
fs.rmSync(tmp, { recursive: true, force: true });
console.log(fails ? `studio keys: ${fails} FAILED` : "studio keys: all ok");
process.exit(fails ? 1 : 0);
