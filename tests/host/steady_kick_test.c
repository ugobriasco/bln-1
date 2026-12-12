/* SPDX-License-Identifier: GPL-3.0-only */
/* (BLN-1, Ugo's, 2026-12-11: "the drums vary a lot, we don't have the classic unz unz") the release's recipes, the
 * Berlin twelve, all on Kick Four: four on the floor in every bar, five minutes each, at the recipe's Motion and again
 * at Motion 69 with Vary 100 (the most Sections, Thin and Groove phrases, fills and Motion's moves short of Breaks):
 * no Thin ghosting or halving it, no Motion drop-out, no fill or sparse B bar cutting it. The Sections still come.
 * And (Ugo's, again: "constant, not intermittent") each as a song, intro to outro: four from its first bar to its last.
 * And (Ugo's, 2026-12-12: "why is the drumline pausing from time to time") the hats with it: never ridden out by
 * Motion's moves, and in a song in a quarter of the way into the intro, out over the outro's last fifth */
#include <stdio.h>
#include <string.h>
#include "amb.h"
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st, (void)d1, (void)d2; }
static int32_t buf[512];
int main(void)
{
    int r, pass, bad = 0, thins = 0;
    for (r = 0; r < EN_NRECIPES; r++)
        for (pass = 0; pass < 3; pass++) {
            int16_t par[P_NPARAMS];
            uint16_t pool;
            int k, bars = 0, steady = 0, thin = 0, hatless = 0, hb = 0;
            uint32_t last = 0;
            int ok = 1;
            if (r || pass) {
                en_play(0);
                en_render(buf, 256, 2048);
            }
            en_init();
            en_piece(r, par, &pool);
            for (k = 0; k < P_NPARAMS; k++)
                if (k != P_TUNE && k != P_MIDI)
                    en_set(k, par[k]);
            en_pool(pool);
            if (pass == 2)                       /* (a song: its intro and outro on four too, Set mode's the same) */
                en_set(P_SMODE, 1);
            if (pass == 1) {
                en_set(P_MOTION, 69);
                en_set(P_VARY, 100);
                en_macro(EN_MAC_ENERGY, -50);    /* (Energy at its bottom: the kick stays, Ugo's "constant") */
            }
            en_seed(5u + (uint32_t)r);
            en_regrow();
            en_play(1);
            for (k = 0; k < (int)((pass == 2 ? 600.0f : 300.0f) * 44100.0f / 256.0f); k++) {
                en_render(buf, 256, 2048);
                if (en_bars >> 4 != last) {      /* (a bar done, en_bars counts sixteenths: four on the floor all
                                                  * through it?) */
                    if (last >= 2u) {
                        bars++;
                        steady += ok;
                        hatless += hb;
                    }
                    last = en_bars >> 4, ok = 1, hb = 0;
                }
                if (!en_playing)                 /* (the song's end: the grid stopped) */
                    break;
                ok &= en_lane[1] == 0x1111u;
                hb |= en_fader[4] < 0.3f || en_mx_db[4] < -10.0f;   /* (the hats' part out, or ridden out) */
                thin += en_section == 3;
            }
            printf("  %-8s %s %2d: four on the floor in %d of %d bars, hats out %d (Thin %s)\n", en_piece_name(r),
                   pass == 2 ? "Song, Motion" : pass ? "Energy -50, Motion" : "Motion", pass == 1 ? 69 : par[P_MOTION], steady, bars,
                   hatless, thin ? "heard" : "none");
            if (hatless > (pass == 2 ? 16 : 0)) {    /* (a song: its first phrase and its last bars, ~12 of 224) */
                printf("FAIL %s: the hats out for %d bars\n", en_piece_name(r), hatless);
                bad = 1;
            }
            thins += pass == 1 && thin;
            if (bars < 100 || steady != bars) {
                printf("FAIL %s %s %d: the kick left four on the floor in %d of %d bars\n", en_piece_name(r),
                       pass == 2 ? "Song, Motion" : pass ? "Energy -50, Motion" : "Motion", pass == 1 ? 69 : par[P_MOTION], bars - steady, bars);
                bad = 1;
            }
        }
    if (thins < EN_NRECIPES / 2) {               /* (the Sections still there: the kick held through them) */
        printf("FAIL Motion 69: a Thin phrase in only %d of %d recipes\n", thins, EN_NRECIPES);
        bad = 1;
    }
    if (!bad)
        printf("steady kick: the Berlin recipes four on the floor in every bar\n");
    return bad;
}
