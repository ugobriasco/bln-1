/* SPDX-License-Identifier: GPL-3.0-only */
/* (BLN-1, Ugo's, 2026-12-19: "compatible with whatever mixing device is connected, midiwise") the grid following a
 * MIDI clock, as a DJ mixer's or a laptop's comes in: its tempo measured to the tenth (128.4), the kick on the clock's
 * beats to the sample (stamped ticks, USB's 1 ms jitter) or to a block (unstamped: the web, the host), a Start on its
 * first tick, a Song Position then Continue mid-bar waiting for the bar line, PLAY pressed while the clock runs on
 * its next bar, the tempo kept when the clock goes, a tempo ride followed, and Setup's MIDI Off ignoring it all */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "amb.h"

static int32_t buf[512];
static uint32_t now;                             /* the samples rendered (the engine's own clock counts the same) */
static double kicks[4096];
static int nk, rec;
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    if (rec && st == 0x99 && d1 == 36 && d2 && nk < 4096)
        kicks[nk++] = (double)en_host_at;
}
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL "); printf(__VA_ARGS__); printf("\n"); fails++; } \
                           else { printf("  ok   "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint32_t rng = 12345u;
static double urand(void) { rng = rng * 1664525u + 1013904223u; return (double)(rng >> 8) / 16777216.0; }

/* the outside: a clock at bpm from t0 (samples), ticks numbered from 0; each arrives up to jit samples late; stamped
 * (as the FM-1's) or not */
typedef struct {
    double bpm, t0, jit;
    int stamped;
    long next;                                   /* the next tick's number */
} clk_t;
static double tick_at(const clk_t *c, long i) { return c->t0 + (double)i * 44100.0 * 60.0 / (c->bpm * 24.0); }
static uint32_t stamp(double t) { return ((uint32_t)(t / (double)EN_RT_SAMPLES) & 0xFFFFu) | 1u; }

/* one block: the ticks that came during the last one posted (the UI's midi_in), then rendered */
static void block(clk_t *c)
{
    if (c) {
        while (tick_at(c, c->next) + c->jit * urand() < (double)now) {
            const double t = tick_at(c, c->next) + c->jit * urand();
            en_clock(EN_CLK_TICK, c->stamped ? (int)stamp(t) : 0);
            c->next++;
        }
    }
    en_rt_now = c && c->stamped ? (stamp((double)now) & ~1u) | EN_RT_LIVE : 0;
    en_render(buf, 256, 2048);
    now += 256;
}
static void run(clk_t *c, double secs)
{
    const double end = now + secs * 44100.0;
    while (now < end)
        block(c);
}

static void piece(int r)
{
    int16_t par[P_NPARAMS];
    uint16_t pool;
    static int inited;
    int k;
    if (inited) {
        en_clock(EN_CLK_STOP, 0);
        en_play(0);
        en_render(buf, 256, 2048);
        now += 256;
    }
    inited = 1;
    en_init();
    en_piece(r, par, &pool);
    for (k = 0; k < P_NPARAMS; k++)
        if (k != P_TUNE && k != P_MIDI)
            en_set(k, par[k]);
    en_set(P_MIDI, 1);
    en_pool(pool);
    en_seed(7u);
    en_regrow();
    en_render(buf, 256, 2048);
    now += 256;
}

/* the kicks heard against the clock's beats: the worst error (samples) of those near a beat, after `from`; *off how
 * many beats in that span had no kick near them (Pickup's extra kicks, on sixteenths, left out) */
static double kick_err(const clk_t *c, double from, int *off)
{
    const double beat = 44100.0 * 60.0 / c->bpm;
    double worst = 0.0, b0 = 1e30, b1 = -1e30;
    int i, near = 0;
    for (i = 0; i < nk; i++) {
        const double x = (kicks[i] - c->t0) / beat, e = (x - floor(x + 0.5)) * beat;
        if (kicks[i] < from || fabs(e) > beat / 8.0)
            continue;
        near++;
        b0 = fmin(b0, floor(x + 0.5)), b1 = fmax(b1, floor(x + 0.5));
        if (fabs(e) > worst)
            worst = fabs(e);
    }
    *off = near ? (int)(b1 - b0 + 1.0) - near : 1;
    return worst;
}

/* the first kick's beat, from the outside's top */
static int first_beat(const clk_t *c)
{
    return nk ? (int)floor((kicks[0] - c->t0) / (44100.0 * 60.0 / c->bpm) + 0.5) : -1;
}

int main(void)
{
    const int r = 0;                             /* (Ufer: a four on the floor all through) */
    {   /* a Start, then a clock at 128.4, stamped, USB's jitter: the tempo to the tenth, the kick on its beats */
        clk_t c = {128.4, 0.0, 44.0, 1, 0};
        int off;
        double w;
        piece(r);
        c.t0 = now + 1000.0;
        nk = 0, rec = 1;
        en_clock(EN_CLK_START, (int)stamp(c.t0 - 30.0));
        run(&c, 20.0);
        rec = 0;
        w = kick_err(&c, c.t0 + 4.0 * 44100.0, &off);
        printf("     stamped: %.2f BPM, %d kicks, worst %.1f samples off the beat\n", (double)en_bpm, nk, w);
        CHECK(en_ext && en_playing, "a Start and a clock: following, playing");
        CHECK(fabs((double)en_bpm - 128.4) < 0.05, "the tempo measured: %.3f (128.4)", (double)en_bpm);
        CHECK(nk > 30 && !off && w < 64.0, "the kick on every one of the clock's beats, stamped, 1 ms jitter: worst %.1f "
              "samples", w);
        CHECK(first_beat(&c) == 0, "the first kick on the Start's first tick (beat %d)", first_beat(&c));
    }
    {   /* the same unstamped (the web emulator's Web MIDI, the host): within a block or so */
        clk_t c = {128.4, 0.0, 0.0, 0, 0};
        int off;
        double w;
        piece(r);
        c.t0 = now + 1000.0;
        nk = 0, rec = 1;
        en_clock(EN_CLK_START, 0);
        run(&c, 20.0);
        rec = 0;
        w = kick_err(&c, c.t0 + 4.0 * 44100.0, &off);
        printf("     unstamped: %.2f BPM, worst %.1f samples\n", (double)en_bpm, w);
        CHECK(fabs((double)en_bpm - 128.4) < 0.3, "unstamped: the tempo %.2f", (double)en_bpm);
        CHECK(nk > 30 && !off && w < 400.0, "unstamped: the kick within a block and a half of the beat (%.1f)", w);
    }
    {   /* a tempo ride: 124 to 130 over 16 s, as a DJ's pitch fader; then the clock gone, its tempo kept */
        clk_t c = {124.0, 0.0, 44.0, 1, 0};
        int i, off;
        piece(r);
        c.t0 = now + 500.0;
        en_clock(EN_CLK_START, (int)stamp(c.t0));
        run(&c, 4.0);
        for (i = 0; i < 64; i++) {             /* (re-anchored each step, the tick numbers kept) */
            const double t = tick_at(&c, c.next);
            c.bpm += 6.0 / 64.0;
            c.t0 = t - (double)c.next * 44100.0 * 60.0 / (c.bpm * 24.0);
            run(&c, 0.25);
        }
        nk = 0, rec = 1;
        run(&c, 6.0);
        rec = 0;
        kick_err(&c, 0.0, &off);
        CHECK(fabs((double)en_bpm - 130.0) < 0.1 && !off, "a ride to 130 followed: %.2f, %d beats without a kick",
              (double)en_bpm, off);
        run(0, 1.5);
        CHECK(!en_ext && en_playing, "the clock gone: on by itself");
        CHECK(fabs((double)en_bpm - 130.0) < 0.1 && en_par_now(P_TEMPO) == 130, "its tempo kept: %.2f, Tempo %d",
              (double)en_bpm, en_par_now(P_TEMPO));
    }
    {   /* a Song Position mid-bar, then Continue: silent till the outside's next bar line, then the kick on it */
        clk_t c = {125.0, 0.0, 0.0, 1, 0};
        const long spp = 18;                     /* (bar 2, its third sixteenth) */
        int was, off;
        piece(r);
        c.t0 = now + 300.0 - (double)spp * 6.0 * 44100.0 * 60.0 / (125.0 * 24.0);
        c.next = spp * 6;
        run(&c, 1.0);                            /* (the clock running, the outside stopped) */
        CHECK(en_ext && !en_playing, "a clock alone: followed, not playing");
        en_clock(EN_CLK_SPP, (int)spp);
        en_clock(EN_CLK_CONTINUE, (int)stamp(now));
        c.next = spp * 6;
        c.t0 = now + 200.0 - (double)spp * 6.0 * 44100.0 * 60.0 / (125.0 * 24.0);
        nk = 0, rec = 1;
        was = 0;
        while (!en_playing && now < c.t0 + 4.0 * 44100.0 * 2.0)
            block(&c), was++;
        {
            const double bar = c.t0 + 192.0 * 44100.0 * 60.0 / (125.0 * 24.0);
            CHECK(en_playing && fabs((double)now - bar) < 600.0, "SPP 18 + Continue: playing on the next bar line "
                  "(%.0f samples from it)", (double)now - bar);
        }
        run(&c, 8.0);
        rec = 0;
        kick_err(&c, 0.0, &off);
        CHECK(nk > 10 && !off, "then the kick on the beats (%d kicks, %d beats without)", nk, off);
        CHECK(first_beat(&c) == 8, "the first on the bar line (beat %d, 8)", first_beat(&c));
        en_clock(EN_CLK_STOP, 0);
        run(&c, 0.5);
        CHECK(!en_playing && en_ext, "a Stop: stopped, the clock still followed");
        /* PLAY pressed with the outside running (a Start, then its clock): on its next bar line */
        en_clock(EN_CLK_START, (int)stamp(now));
        c.t0 = now + 100.0, c.next = 0;
        run(&c, 0.3);
        en_play(0);                              /* (stopped here, the outside on) */
        run(&c, 1.0);
        CHECK(!en_playing, "PLAY stopped by hand, the clock on");
        en_play(1);
        run(&c, 0.05);
        CHECK(!en_playing && en_ext_arm == 1, "PLAY with the clock running: armed for its bar");
        {
            const double bar = 1.0 + floor(((double)now - c.t0) / (96.0 * 44100.0 * 60.0 / (125.0 * 24.0)));
            const double at = c.t0 + bar * 96.0 * 44100.0 * 60.0 / (125.0 * 24.0);
            while (!en_playing && now < at + 44100.0)
                block(&c);
            CHECK(en_playing && fabs((double)now - at) < 600.0, "and on it (%.0f samples)", (double)now - at);
        }
    }
    {   /* Setup's MIDI on Off (2: no sync): a clock ignored */
        clk_t c = {140.0, 0.0, 0.0, 1, 0};
        piece(r);
        en_set(P_MIDI, 2);
        c.t0 = now + 100.0;
        en_clock(EN_CLK_START, 0);
        run(&c, 2.0);
        CHECK(!en_ext && !en_playing, "MIDI Off: the clock and its Start ignored");
        en_set(P_MIDI, 1);
        run(&c, 1.0);
        CHECK(en_ext, "MIDI Sync again: followed");
    }
    if (!fails)
        printf("midi sync: the grid locked to a MIDI clock\n");
    return fails != 0;
}
