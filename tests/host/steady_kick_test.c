/* SPDX-License-Identifier: GPL-3.0-only */
/* (BLN-1, Ugo's, 2026-12-11: "the drums vary a lot, we don't have the classic unz unz") the release's recipes, the
 * Berlin twelve, all on Kick Four: four on the floor in every bar, five minutes each, at the recipe's Motion and again
 * at Motion 69 with Vary 100 (the most Sections, Thin and Groove phrases, fills and Motion's moves short of Breaks):
 * no Thin ghosting or halving it, no Motion drop-out, no fill or sparse B bar cutting it. The Sections still come */
#include <stdio.h>
#include <string.h>
#include "amb.h"
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st, (void)d1, (void)d2; }
static int32_t buf[512];
int main(void)
{
    int r, pass, bad = 0, thins = 0;
    for (r = 0; r < EN_NRECIPES; r++)
        for (pass = 0; pass < 2; pass++) {
            int16_t par[P_NPARAMS];
            uint16_t pool;
            int k, bars = 0, steady = 0, thin = 0;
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
            if (pass) {
                en_set(P_MOTION, 69);
                en_set(P_VARY, 100);
            }
            en_seed(5u + (uint32_t)r);
            en_regrow();
            en_play(1);
            for (k = 0; k < (int)(300.0f * 44100.0f / 256.0f); k++) {
                en_render(buf, 256, 2048);
                if (en_bars >> 4 != last) {      /* (a bar done, en_bars counts sixteenths: four on the floor all
                                                  * through it?) */
                    if (last >= 2u) {
                        bars++;
                        steady += ok;
                    }
                    last = en_bars >> 4, ok = 1;
                }
                ok &= en_lane[1] == 0x1111u;
                thin += en_section == 3;
            }
            printf("  %-8s Motion %2d: four on the floor in %d of %d bars (Thin %s)\n",
                   en_piece_name(r), pass ? 69 : par[P_MOTION], steady, bars, thin ? "heard" : "none");
            thins += pass && thin;
            if (bars < 100 || steady != bars) {
                printf("FAIL %s Motion %d: the kick left four on the floor in %d of %d bars\n", en_piece_name(r),
                       pass ? 69 : par[P_MOTION], bars - steady, bars);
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
