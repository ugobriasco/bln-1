// SPDX-License-Identifier: GPL-3.0-only
// DUB-1 in an AudioWorklet: amb.wasm is the whole FM-1 app (web/emu/amb_web.c). Each render
// quantum asks it for 128 frames, which runs the device's clock forward; between quanta the page's
// input goes in and, about 30 times a second, the screen, the lights, any saved objects and what the
// screen reader was told (fm1-reader's SysEx frames, from announce.c) go out. While the page's reader is
// on, the HELLO that keeps the firmware talking is sent from here, every 2 s of audio time, so a page in
// a background tab (its timers slowed) does not lose it.
const RD_HELLO = [0x7d, 0x53, 0x52, 1, 1], RD_BYE = [0x7d, 0x53, 0x52, 2], RD_WHERE = [0x7d, 0x53, 0x52, 3];

const clock = globalThis.performance ? () => globalThis.performance.now() : () => Date.now();

class Amb extends AudioWorkletProcessor {
  constructor() {
    super();
    this.ex = null;
    this.input = null;
    this.sentBlits = -1;
    this.sentWrites = -1;
    this.lastFrame = 0;
    this.busy = 0;
    this.frames = 0;
    this.reader = false;
    this.follow = false;
    this.syn = false;
    this.listen = false;
    this.lastHello = 0;
    this.port.onmessage = (e) => this.onMessage(e.data);
  }

  async onMessage(m) {
    if (m.type === "load") {
      const now = () => BigInt(Math.round(currentTime * 1e9));
      const wasi = {
        clock_time_get: (id, prec, out) => {
          new DataView(this.mem.buffer).setBigUint64(out, now(), true);
          return 0;
        },
        fd_write: (fd, iov, n, out) => { new DataView(this.mem.buffer).setUint32(out, 0, true); return 0; },
        proc_exit: () => {},
      };
      const stub = new Proxy(wasi, { get: (t, k) => (k in t ? t[k] : () => 0) });
      const env = new Proxy({}, { get: () => () => 0 });
      const { instance } = await WebAssembly.instantiate(m.wasm, { wasi_snapshot_preview1: stub, env });
      this.ex = instance.exports;
      this.mem = this.ex.memory;
      if (this.ex._initialize) this.ex._initialize();
      const max = this.ex.web_store_max();          // (1.5.0: each object its own, the frame store's region 272 KB)
      const cap = (o) => (this.ex.web_store_cap ? this.ex.web_store_cap(o) : max);
      for (const [obj, bytes] of Object.entries(m.store || {})) {
        const b = new Uint8Array(bytes).subarray(0, cap(+obj));
        if (!this.ex.web_store(+obj)) continue;
        new Uint8Array(this.mem.buffer, this.ex.web_store(+obj), b.length).set(b);
        this.ex.web_store_set_len(+obj, b.length);
      }
      this.sentWrites = this.ex.web_store_writes();
      this.ex.web_master(m.master ?? 2800);
      this.ex.web_boot();
      this.port.postMessage({ type: "ready", follows: !!this.ex.web_mirrored });
    } else if (!this.ex) {
      return;
    } else if (m.type === "buttons") {
      this.ex.web_buttons(m.mask >>> 0);
    } else if (m.type === "keys") {
      this.ex.web_keys(m.mask >>> 0);
    } else if (m.type === "enc") {
      this.ex.web_enc(m.role, m.n | 0);
    } else if (m.type === "master") {
      this.ex.web_master(m.value | 0);
    } else if (m.type === "audition") {             // (BLN-1) BLN Web Studio's instrument window: a key of it played
      if (this.ex.web_audition) this.ex.web_audition(m.t | 0, m.semi | 0, m.on ? 1 : 0);
    } else if (m.type === "page") {                 // (BLN-1) BLN Web Studio's: a page (a V_*), its slot and lane, at once
      if (this.ex.web_page) this.ex.web_page(m.v | 0, m.slot | 0, m.lane | 0);
    } else if (m.type === "follow") {               // (BLN-1) what's done on it told with each frame, from here on, or not
      this.follow = !!m.on;
      if (this.follow && this.ex.web_mirrored) this.ex.web_mirrored(1);
    } else if (m.type === "midi") {                 // MIDI in (the page's Web MIDI): one message
      if (this.ex.web_midi) this.ex.web_midi(m.st >>> 0, m.d1 >>> 0, m.d2 >>> 0);
    } else if (m.type === "reader") {               // the screen reader on (HELLO now, then every 2 s) or off (BYE)
      this.reader = !!m.on;
      this.sysex(this.reader ? RD_HELLO : RD_BYE);
      this.lastHello = currentTime;
    } else if (m.type === "setload") {              // (1.5.0) a set to hear: into the slots, as the FM-1 loads one
      const b = new Uint8Array(m.bytes);
      let rc = -1;
      if (this.ex.web_set_load && b.length <= 16128) {
        new Uint8Array(this.mem.buffer, this.ex.web_set_buf(), b.length).set(b);
        if (this.ex.web_set_piece) this.ex.web_set_piece(m.piece | 0);
        rc = this.ex.web_set_load(b.length);
      }
      this.port.postMessage({ type: "setloaded", rc });
    } else if (m.type === "synput") {               // (BLN-1) BLN Studio's: a song's synth recording, [events, knobs, bytes], in
      if (this.ex.web_syn_put) {
        const b = new Uint8Array(m.bytes);          // (web_syn_buf's: 2 bytes, 14 knobs, 2 an event)
        new Uint8Array(this.mem.buffer, this.ex.web_syn_buf(), b.length).set(b);
        this.ex.web_syn_put(m.id | 0, b[1], m.knobs ? 1 : 0);
        this.syn = true;
      }
    } else if (m.type === "notes") {                // (BLN-1) BLN Studio's: a song's pings or bass of 2 or 4 bars (web_notes), in
      if (this.ex.web_notes) {
        const b = new Uint8Array(m.bytes);
        new Uint8Array(this.mem.buffer, this.ex.web_notes_buf(), 64).fill(0).set(b.subarray(0, 64));
        this.ex.web_notes(m.song | 0, m.track | 0, m.bars | 0);
      }
    } else if (m.type === "listen") {               // (BLN-1) what the parts play told with each frame, from here on, or not
      this.listen = !!m.on;
      if (this.ex.web_played) this.ex.web_played();
    } else if (m.type === "where") {                // say the whole screen
      if (this.reader) this.sysex(RD_WHERE);
    }
  }

  sysex(bytes) {                                    // a frame to the firmware: the bytes between F0 and F7
    const ex = this.ex;
    new Uint8Array(this.mem.buffer, ex.web_sysex_buf(), bytes.length).set(bytes);
    ex.web_sysex(bytes.length);
  }

  publish() {
    const ex = this.ex;
    const blits = ex.web_blits();
    const msg = { type: "frame", buttons: ex.web_lit_buttons() >>> 0, keys: ex.web_lit_keys() >>> 0 };
    if (ex.web_peek) { msg.bars = ex.web_peek(0); msg.playing = ex.web_peek(2); }   // (BLN Web Studio's playhead: the sixteenths)
    if (this.frames >= 44100) {                       // the share of real time spent running the device
      msg.load = Math.round(100 * this.busy / (this.frames / 44.1));
      this.busy = this.frames = 0;
    }
    const transfer = [];
    if (blits !== this.sentBlits) {
      this.sentBlits = blits;
      msg.fb = new Uint16Array(this.mem.buffer, ex.web_fb(), 240 * 240).slice();
      transfer.push(msg.fb.buffer);
    }
    if (this.follow && ex.web_mirrored) {
      const n = ex.web_mirrored(0);
      msg.did = new Uint8Array(this.mem.buffer, ex.web_mir_buf(), n).slice();
      if (ex.web_show) msg.show = new Uint8Array(this.mem.buffer, ex.web_mir_buf(), ex.web_show()).slice();   // (for the FM-1's screen)
    }
    if (this.syn) {                                 // (told from the first one put on)
      msg.song = ex.web_peek(5);
      const n = ex.web_syn();
      if (n) msg.syn = new Uint8Array(this.mem.buffer, ex.web_syn_buf(), n).slice();
    }
    if (this.listen && ex.web_played) {
      const n = ex.web_played();
      if (n) msg.played = new Uint32Array(this.mem.buffer, ex.web_played_buf(), 2 * n).slice();
    }
    const said = ex.web_said_len();
    if (said) {
      msg.said = new Uint8Array(this.mem.buffer, ex.web_said_buf(), said).slice();
      ex.web_said_clear();
    }
    const writes = ex.web_store_writes();
    if (writes !== this.sentWrites) {
      this.sentWrites = writes;
      msg.store = {};
      for (let o = 0; o < ex.web_nobj(); o++) {
        const n = ex.web_store_len(o);
        if (n >= 0) msg.store[o] = new Uint8Array(this.mem.buffer, ex.web_store(o), n).slice();
      }
    }
    this.port.postMessage(msg, transfer);
  }

  process(inputs, outputs) {
    if (!this.ex) return true;
    const out = outputs[0];
    const n = out[0].length;
    const t0 = clock();
    this.ex.web_render(n);
    this.busy += clock() - t0;
    this.frames += n;
    out[0].set(new Float32Array(this.mem.buffer, this.ex.web_out_l(), n));
    if (out[1]) out[1].set(new Float32Array(this.mem.buffer, this.ex.web_out_r(), n));
    if (this.reader && currentTime - this.lastHello >= 2) {
      this.lastHello = currentTime;
      this.sysex(RD_HELLO);
    }
    if (currentTime - this.lastFrame >= 1 / 30) {
      this.lastFrame = currentTime;
      this.publish();
    }
    return true;
  }
}

registerProcessor("amb", Amb);
