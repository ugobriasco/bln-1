/* SPDX-License-Identifier: GPL-3.0-only */
/* DUB-1 in the browser: the host simulator (host/amb_host.c: the whole app, UI and instrument,
 * against a simulated FM-1) compiled to WebAssembly and run in an AudioWorklet (from X0X's). The worklet asks
 * for audio; producing it advances the device's clock one millisecond at a time, which runs the
 * engine every 256 samples (the I2S half buffer) and the UI every 16 ms, as on the FM-1. The page
 * sends input, and reads the screen, the lights and the saved objects back through these exports.
 *
 *   web/emu/build.sh   ->  build/emu/amb.wasm (+ the page) */
#include <stdint.h>

static void web_audio(const int32_t *blk, uint32_t n);
#include "../../host/amb_host.c"

#undef __attribute__

/* output ring, stereo float, filled by run_ms, drained by web_render */
#define RING 4096u
static float ring[RING * 2];
static uint32_t ring_w, ring_r;
static void web_audio(const int32_t *blk, uint32_t n)
{
    uint32_t k;
    for (k = 0; k < n; k++) {
        uint32_t i = (ring_w++ % RING) * 2u;
        ring[i] = (float)blk[2 * k] / 8388608.0f;
        ring[i + 1] = (float)blk[2 * k + 1] / 8388608.0f;
    }
}

static float out_l[1024], out_r[1024];
__attribute__((used, visibility("default"))) float *web_out_l(void) { return out_l; }
__attribute__((used, visibility("default"))) float *web_out_r(void) { return out_r; }

/* n frames (<= 1024) into out_l / out_r: the device runs until they exist */
__attribute__((used, visibility("default"))) void web_render(uint32_t n)
{
    uint32_t k;
    if (n > 1024u)
        n = 1024u;
    while (ring_w - ring_r < n) {
        en_web_song = (uint8_t)proj.piece;
        run_ms(1);
    }
    for (k = 0; k < n; k++) {
        uint32_t i = (ring_r++ % RING) * 2u;
        out_l[k] = ring[i];
        out_r[k] = ring[i + 1];
    }
}

/* a screen reader (fm1-reader): the page writes a SysEx frame (the bytes between F0 and F7) to web_sysex_buf and
 * calls web_sysex(n); what the firmware says back, whole F0..F7 frames, from web_said_buf (web_said_len bytes;
 * web_said_clear when read) */
static uint8_t said_buf[4096], sx_in[64];
static uint32_t said_n;
static void web_said(const uint8_t *p, uint32_t n)
{
    if (said_n + n <= sizeof said_buf) {
        memcpy(said_buf + said_n, p, n);
        said_n += n;
    }
}
__attribute__((used, visibility("default"))) uint8_t *web_said_buf(void) { return said_buf; }
__attribute__((used, visibility("default"))) uint32_t web_said_len(void) { return said_n; }
__attribute__((used, visibility("default"))) void web_said_clear(void) { said_n = 0; }
__attribute__((used, visibility("default"))) uint8_t *web_sysex_buf(void) { return sx_in; }
__attribute__((used, visibility("default"))) void web_sysex(uint32_t n) { ann_frame(sx_in, n > sizeof sx_in ? sizeof sx_in : n, now_ms); }

__attribute__((used, visibility("default"))) void web_boot(void) { boot(); }
__attribute__((used, visibility("default"))) void web_buttons(uint32_t m) { held_btn = m; }
__attribute__((used, visibility("default"))) void web_keys(uint32_t m) { held_keys = m; }
__attribute__((used, visibility("default"))) void web_enc(int role, int32_t n)
{
    if (role >= 0 && role < NE)
        enc_acc[role] += n;
}
__attribute__((used, visibility("default"))) void web_master(uint32_t v) { master = v > 4096u ? 4096u : v; }
/* MIDI in (the page's Web MIDI): one message, as the FM-1's USB gets it (a USB-MIDI packet, cable 0), into the queue
 * plat_midi_in drains, as the host's "midi" command */
__attribute__((used, visibility("default"))) void web_midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    const uint32_t cin = st >= 0xF0u ? 0x0Fu : st >> 4;
    if (mi_w - mi_r < MQ)
        min_q[mi_w++ % MQ] = cin | (st & 0xFFu) << 8 | (d1 & 0x7Fu) << 16 | (d2 & 0x7Fu) << 24;
}
/* (BLN-1, Ugo 2026-12-16) BLN Web Studio's instrument window: its keys played here, as the FM-1's keys play the
 * instrument while the window is open (amb.c's en_audition: t 0 chord, 1 pings, 2 bass, 3.. a drum lane) */
__attribute__((used, visibility("default"))) void web_audition(int t, int semi, int on) { en_audition(t, semi, on); }
/* (BLN-1, Ugo 2026-12-27) BLN Web Studio's: this BLN-1 on a page at once (a V_*; the desk's and the Play pages with the
 * desk's keys), with the Chords slot and the Pattern lane, no buttons pressed */
__attribute__((used, visibility("default"))) void web_page(int v, int slot, int lane)
{
    if (v < 0 || v >= NVIEWS || v == V_STRIP || v == V_SIREN || v == V_STEP)
        return;
    if (ui.perf != (v == V_PERF || syn_page(v)))
        perf_set(!ui.perf);
    ui.slot = (uint8_t)(slot < 0 ? 0 : slot % EN_NPROG), ui.lane = (uint8_t)(lane < 0 ? 0 : lane % EN_NDRUM);
    set_view(v);
}
/* and what's done on it, for the Studio to do the same (ui.c's sxw_mirror; an FM-1 connected gives its presses and turns
 * to this BLN-1: setwire.c's DONGLE): into web_mir_buf, its length. fresh: nothing done before now counts */
static uint8_t web_mir[512];
__attribute__((used, visibility("default"))) uint8_t *web_mir_buf(void) { return web_mir; }
__attribute__((used, visibility("default"))) uint32_t web_mirrored(int fresh) { return sxw_mirror(web_mir, fresh); }
/* and what the FM-1's own screen shows meanwhile: this BLN-1's song place and spectrum (ui.c's sxw_show), into web_mir_buf
 * too, its length; the Studio sends it on with DONGLE */
__attribute__((used, visibility("default"))) uint32_t web_show(void) { return sxw_show(web_mir); }
/* (BLN-1, Ugo 2026-12-27) the Play synth's recording, for BLN Studio to keep with its song: in web_syn_buf the id it was
 * put with, how many events, the synth's knobs (EN_SY_*), then the events (step, note | 0x80 let go).
 * web_syn(): its length if it changed since last asked or put, else 0, also while one is being recorded.
 * web_syn_put(id, n, knobs): the buffer's (id and count aside) put in place of the one there, n 0 none; knobs 0: the
 * synth's own stay */
#define SYN_AT (2 + EN_NSY)
static uint8_t web_synb[SYN_AT + 2 * EN_NSYEV], web_syn_was[sizeof web_synb], web_syn_id;
static uint32_t web_syn_take(void)
{
    int i;
    memset(web_synb, 0, sizeof web_synb);
    web_synb[0] = web_syn_id;
    for (i = 0; i < EN_NSY; i++)
        web_synb[2 + i] = (uint8_t)ui.syn[i];
    web_synb[1] = (uint8_t)en_syn_loop_get(web_synb + SYN_AT);
    return SYN_AT + 2u * web_synb[1];
}
__attribute__((used, visibility("default"))) uint8_t *web_syn_buf(void) { return web_synb; }
__attribute__((used, visibility("default"))) uint32_t web_syn(void)
{
    uint32_t n;
    if (en_syn_loop != EN_SL_EMPTY && en_syn_loop != EN_SL_LOOP)
        return 0;
    n = web_syn_take();
    if (!memcmp(web_synb, web_syn_was, sizeof web_synb))
        return 0;
    memcpy(web_syn_was, web_synb, sizeof web_synb);
    return n;
}
__attribute__((used, visibility("default"))) void web_syn_put(int id, int n, int knobs)
{
    int i;
    web_syn_id = (uint8_t)id;
    if (knobs)
        for (i = 0; i < EN_NSY; i++) {
            ui.syn[i] = (int8_t)(web_synb[2 + i] > 100 ? 100 : web_synb[2 + i]);
            en_synth(i, i == EN_SY_LEVEL ? syn_level() : ui.syn[i]);
        }
    en_syn_loop_put(web_synb + SYN_AT, n < 0 ? 0 : n);
    if (n > 0)
        syn_engine(1);                           /* (it plays on any page: syn_tick turns it off once the loop is gone) */
    web_syn_take();
    memcpy(web_syn_was, web_synb, sizeof web_synb);
}
/* (BLN-1, Ugo 2026-12-27) for BLN Studio's Clips: web_played(): how many events since last asked (512 at most), two words each
 * in web_played_buf (amb.c's web_ev). web_notes(): a song's (0..7) pings (1) or bass (2) of 2 or 4 bars, its bars * 16 steps
 * in web_notes_buf as a set has them, the first bar the set's own; bars 0 or 1: no more than the set's */
static uint32_t web_plb[EN_WEB_NEV][2], web_plr;
static uint8_t web_ntb[64];
__attribute__((used, visibility("default"))) uint32_t *web_played_buf(void) { return web_plb[0]; }
__attribute__((used, visibility("default"))) uint32_t web_played(void)
{
    uint32_t n = 0;
    if (en_web_evn - web_plr > EN_WEB_NEV)
        web_plr = en_web_evn - EN_WEB_NEV;
    for (; web_plr != en_web_evn; web_plr++, n++)
        memcpy(web_plb[n], en_web_ev[web_plr % EN_WEB_NEV], sizeof web_plb[n]);
    return n;
}
__attribute__((used, visibility("default"))) uint8_t *web_notes_buf(void) { return web_ntb; }
__attribute__((used, visibility("default"))) void web_notes(int song, int track, int bars)
{
    if (song < 0 || song > 7 || track < EN_NT_PINGS || track > EN_NT_BASS)
        return;
    memcpy(en_web_notes[song][track], web_ntb, sizeof web_ntb);
    en_web_nbar[song][track] = bars == 2 || bars == 4 ? (uint8_t)bars : 0;
}
/* (1.5.0, step 5) a set to hear first: the page writes a .bln1 SET's bytes to web_set_buf and calls web_set_load(n):
 * taken into the slots as the FM-1 takes a set loaded (APPLY's yes: its pieces into slots 1..n, WORK saved), the
 * engine on its first piece, said and shown on the card. 0 loaded (1: not saved), < 0 refused (project.c's D1C_*) */
static uint8_t web_set[PLAT_FS_MAX];
__attribute__((used, visibility("default"))) uint8_t *web_set_buf(void) { return web_set; }
static int web_set_first;                        /* (BLN-1) the piece it starts on */
__attribute__((used, visibility("default"))) void web_set_piece(int i) { web_set_first = i; }
__attribute__((used, visibility("default"))) int web_set_load(uint32_t n)
{
    int rc;
    if (n > sizeof web_set || n < 44u)
        return -1;
    if ((rc = project_set_mem(web_set, n)) < 0)
        return rc;
    if (web_set_first > 0 && web_set_first < NPIECES)
        project_piece(web_set_first);
    project_apply();
    en_regrow();
    ui.prog_from = en_queue_w();
    ui.cue_from = -1;
    ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
    if (rc)
        mark_dirty();
    else
        ui.dirty = 0;
    say("SET LOADED", proj.name[0] ? proj.name : "");
    card_show("SET LOADED", proj.name[0] ? proj.name : "LOADED", K_ACC, 0);
    return rc;
}
/* (step 7b) a few things to watch, for the tests (tests/host/emu_cues_test.mjs: a set's cues heard here as on the FM-1):
 * 0 the 16ths since PLAY (en_bars), 1 the parts muted (ui.mutes), 2 playing, 3 the parts soloed, 4 the playing piece's
 * cues, 5 the piece, 6 the moves the cues hold, 7 the DJ filter, 8 and 9 the Play synth's loop: its step, its state */
__attribute__((used, visibility("default"))) int web_peek(uint32_t i)
{
    switch (i) {
    case 0: return (int)en_bars;
    case 1: return (int)ui.mutes;
    case 2: return en_playing;
    case 3: return (int)ui.solo;
    case 4: return cue.n;
    case 5: return proj.piece;
    case 6: return (int)cue.moves;
    case 7: return knob_get(K_FILTER);         /* (format 39: the piece's, a cue's ride while it rides) */
    case 8: return en_syn_step;                /* (the Play synth's loop: its step, its state) */
    case 9: return en_syn_loop;
    default: return 0;
    }
}
__attribute__((used, visibility("default"))) uint32_t web_lit_buttons(void) { return lit_btn; }
__attribute__((used, visibility("default"))) uint32_t web_lit_keys(void) { return lit_keys; }
__attribute__((used, visibility("default"))) uint16_t *web_fb(void) { return fb; }
__attribute__((used, visibility("default"))) uint32_t web_blits(void) { return blits; }
__attribute__((used, visibility("default"))) uint32_t web_now(void) { return now_ms; }
__attribute__((used, visibility("default"))) uint32_t web_cpu(void) { return cpu_pct; }

/* saved objects: the page keeps them (IndexedDB since 1.5.0, step 5; localStorage before) and gives them back before boot. (1.5.0) The flash is a simulated
 * NOR now (amb_host.c, the firmware's storage.c on it): objects 0 and 1 (OBJ_PROJ, OBJ_PANEL) go through a buffer, as
 * payloads (an older page's saves still load: 1.4's project then migrated into WORK at the boot, as on a device);
 * object 2 is the frame store's region itself, 0x97000..0xDAFFF (WORK and the sets; the page keeps it in IndexedDB) */
#define WEB_FRAMES OBJ_NOBJ
static uint8_t web_stage[OBJ_NOBJ][PLAT_STORE_MAX];
__attribute__((used, visibility("default"))) uint8_t *web_store(uint32_t obj)
{
    host_nor_init();
    return obj < OBJ_NOBJ ? web_stage[obj] : obj == WEB_FRAMES ? host_nor + FS_BASE : 0;
}
__attribute__((used, visibility("default"))) int web_store_len(uint32_t obj)
{
    if (obj == WEB_FRAMES)
        return (int)(FS_N * FS_SIZE);
    return obj < OBJ_NOBJ ? plat_store_load(obj, web_stage[obj], PLAT_STORE_MAX) : -1;
}
__attribute__((used, visibility("default"))) void web_store_set_len(uint32_t obj, int n)   /* (before the boot) */
{
    if (obj < OBJ_NOBJ && n > 0)
        st_save(obj, web_stage[obj], n > (int)PLAT_STORE_MAX ? PLAT_STORE_MAX : (uint32_t)n);
}
__attribute__((used, visibility("default"))) uint32_t web_store_writes(void) { return store_writes; }
__attribute__((used, visibility("default"))) uint32_t web_nobj(void) { return OBJ_NOBJ + 1u; }
__attribute__((used, visibility("default"))) uint32_t web_store_max(void) { return PLAT_STORE_MAX; }
__attribute__((used, visibility("default"))) uint32_t web_store_cap(uint32_t obj)   /* (1.5.0) an object's bytes at most */
{
    return obj < OBJ_NOBJ ? PLAT_STORE_MAX : obj == WEB_FRAMES ? FS_N * FS_SIZE : 0u;
}
