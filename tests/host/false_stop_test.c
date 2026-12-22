/* SPDX-License-Identifier: GPL-3.0-only */
/* (BLN-1, Ugo's, 2026-12-22) the False stop (EN_FX_STOP, white 14 held), on every Berlin recipe: nothing struck while
 * it is held but one chord, thrown, two beats in; let go, the kick and the chord on the next beat; let go just after a
 * beat, at once; a part muted by hand stays out; PLAY stopped inside it leaves nothing muted; near silence by its end */
#include <stdio.h>
#include <stdint.h>
#include "amb.h"
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)
static uint32_t kicks;                           /* (the kick's notes out, General MIDI's 36: en_hits has the drums as one) */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { kicks += st == 0x99u && d1 == 36u && d2; }
enum { NH = 5 };
static uint32_t was[NH], kwas;
static double pw;                                /* the power of what was rendered last */
static void run(uint32_t n)                      /* n samples */
{
    static int32_t b[2 * 32];
    double s = 0;
    uint32_t i, done = 0;
    while (done < n) {
        const uint32_t k = n - done < 32u ? n - done : 32u;
        en_render(b, k, 4096);
        for (i = 0; i < 2 * k; i++)
            s += (double)b[i] * b[i];
        done += k;
    }
    pw = s / (2.0 * n);
}
static void to16(uint32_t s) { while (en_bars < s) run(32); }   /* till sixteenth s has played (0 the first) */
static void mark(void) { int i; for (i = 0; i < NH; i++) was[i] = en_hits[i]; kwas = kicks; }
static uint32_t since(int i) { return en_hits[i] - was[i]; }
static uint32_t drums(void) { return since(3); }
static uint32_t kick(void) { return kicks - kwas; }
static void start(int piece)
{
    int16_t par[P_NPARAMS];
    uint16_t pool;
    int i;
    en_init();
    en_fx(0), en_mute(0);
    en_piece(piece, par, &pool);
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, par[i]);
    en_pool(pool);
    en_regrow();
    en_play(1);
}
int main(void)
{
    int p;
    for (p = 0; p < EN_NRECIPES; p++) {
        double full;
        uint32_t thr;
        start(p);
        to16(7 * 16 + 1);
        run(44100);
        full = pw;
        /* a bar and a half from the one, pressed just before it */
        to16(10 * 16);
        run(1500);
        en_fx(1u << EN_FX_STOP);
        mark(), thr = en_throws;
        to16(10 * 16 + 8);
        CHECK(en_stop_st == EN_ST_HELD, "piece %d: not held (%d)", p, en_stop_st);
        CHECK(!since(0) && !since(1) && !since(2) && !drums(), "piece %d: struck in the first two beats: chord %u pings %u bass %u drums %u",
              p, since(0), since(1), since(2), drums());
        to16(10 * 16 + 9);
        CHECK(since(0) == 1 && en_throws == thr + 1, "piece %d: the lone chord on beat three (%u)", p, since(0));
        to16(12 * 16 - 1);
        run(1000);
        CHECK(pw < full * 0.02, "piece %d: held, %g of the mix's power", p, pw / full);
        CHECK(since(0) == 1 && !since(1) && !since(2) && !drums(), "piece %d: struck while held", p);
        en_fx(0);                                /* let go in the last sixteenth: the one */
        CHECK(!drums(), "piece %d: back before the beat", p);
        mark();
        to16(12 * 16);
        CHECK(!since(0) && !drums(), "piece %d: back before the one", p);
        to16(12 * 16 + 1);
        CHECK(en_stop_st == EN_ST_OFF && since(0) == 1 && kick() >= 1, "piece %d: on the one: st %d chord %u kick %u", p,
              en_stop_st, since(0), kick());
        run(44100);
        CHECK(pw > full * 0.4, "piece %d: back, %g of the mix's power", p, pw / full);
        /* let go a touch late, after beat two: at once, not a beat on */
        to16(14 * 16);
        en_fx(1u << EN_FX_STOP);
        to16(15 * 16 + 5);
        mark();
        run(600);
        CHECK(!kick(), "piece %d: kick while held", p);
        en_fx(0);
        run(64);
        CHECK(en_stop_st == EN_ST_OFF && kick() == 1 && since(0) == 1, "piece %d: a touch late: st %d kick %u chord %u", p,
              en_stop_st, kick(), since(0));
        /* later than that: the next beat */
        to16(16 * 16);
        en_fx(1u << EN_FX_STOP);
        to16(17 * 16 + 2);
        en_fx(0);
        mark();
        to16(17 * 16 + 4);
        CHECK(!kick() && en_stop_st == EN_ST_LAND, "piece %d: waited for the beat", p);
        to16(17 * 16 + 5);
        CHECK(kick() >= 1 && en_stop_st == EN_ST_OFF, "piece %d: on beat two", p);
        /* the kick and the chord muted by hand: they stay out */
        en_mute(EN_M_KICK | EN_M_CHORD);
        en_fx(1u << EN_FX_STOP);
        to16(19 * 16 - 1);
        mark();
        en_fx(0);
        to16(19 * 16 + 8);
        CHECK(!kick() && !since(0), "piece %d: a muted part came back", p);
        en_mute(0);
        /* stopped inside it, let go, played again: nothing left muted */
        en_fx(1u << EN_FX_STOP);
        run(20000);
        en_play(0);
        run(20000);
        en_fx(0);
        run(1000);
        CHECK(en_stop_st == EN_ST_OFF, "piece %d: still on, stopped", p);
        mark();
        en_play(1);
        run(64);                                 /* (taken: en_bars from 0) */
        to16(16);
        CHECK(kick() >= 4, "piece %d: the kick after a stop inside it (%u)", p, kick());
        /* let go within the sixteenth it was pressed in: the next beat, no chord alone */
        to16(5 * 16);
        en_fx(1u << EN_FX_STOP);
        run(500);
        en_fx(0);
        run(64);
        CHECK(en_stop_st == EN_ST_LAND, "piece %d: a tap", p);
        to16(5 * 16 + 5);
        CHECK(en_stop_st == EN_ST_OFF, "piece %d: a tap, not back", p);
    }
    printf(fails ? "%d failed\n" : "false stop: %d recipes ok\n", fails ? fails : EN_NRECIPES);
    return fails != 0;
}
