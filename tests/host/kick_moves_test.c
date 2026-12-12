/* SPDX-License-Identifier: GPL-3.0-only */
/* (BLN-1, format 46, Ugo's, 2026-12-11: "ghost hits and double kicks", "a rolling tom under the kick") the Berlin
 * recipes' kick moves, five minutes each, as MIDI out shows the hits (the kick 36, the rim's voice 37): the four on the
 * floor never broken; Pickup's extra kicks only on the last sixteenths of a phrase's 2nd, 4th, 6th or 8th bar (none
 * with Pickup Off); Roll's toms off the downbeat and 3 (the rim's own on 2 and 4), many a bar with Roll on, and with
 * every move Off the drums are the old ones (the rim on 2 and 4 alone) */
#include <stdio.h>
#include <string.h>
#include "amb.h"
static int cnt_k[8][16], cnt_r[16], kick_on;
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    const uint32_t s = en_bars & 15u, b = ((en_bars >> 4) + 1u) & 7u;   /* (the step the hit is on, its bar in the
                                                  * phrase: en_bars a bar behind the engine's count) */
    (void)d2;
    if (!kick_on || st != 0x99)
        return;
    if (d1 == 36)
        cnt_k[b][s]++;
    else if (d1 == 37)
        cnt_r[s]++;
}
static int32_t buf[512];
int main(void)
{
    int r, pass, bad = 0;
    for (r = 0; r < EN_NRECIPES; r++)
        for (pass = 0; pass < 2; pass++) {
            int16_t par[P_NPARAMS];
            uint16_t pool;
            int k, b, s, extra = 0, wrong = 0, toms = 0, tomwrong = 0;
            if (r || pass) {
                en_play(0);
                en_render(buf, 256, 2048);
            }
            en_init();
            en_piece(r, par, &pool);
            if (pass)
                par[P_KPICK] = par[P_ROLL] = par[P_SHAPE] = 0;
            for (k = 0; k < P_NPARAMS; k++)
                if (k != P_TUNE && k != P_MIDI)
                    en_set(k, par[k]);
            en_pool(pool);
            en_seed(9u + (uint32_t)r);
            en_regrow();
            memset(cnt_k, 0, sizeof cnt_k), memset(cnt_r, 0, sizeof cnt_r);
            kick_on = 1;
            en_play(1);
            for (k = 0; k < (int)(300.0f * 44100.0f / 256.0f); k++)
                en_render(buf, 256, 2048);
            kick_on = 0;
            for (b = 0; b < 8; b++)
                for (s = 0; s < 16; s++) {
                    if (s & 3) {
                        extra += cnt_k[b][s];
                        if (cnt_k[b][s] && !((s == 15 && (b & 1)) || (s == 14 && b == 7)))
                            wrong += cnt_k[b][s];
                    } else if (cnt_k[b][s] < 10) {
                        wrong++;                 /* (a beat that hardly ever had its kick) */
                    }
                }
            for (s = 0; s < 16; s++)
                if (s != 4 && s != 12)
                    toms += cnt_r[s], tomwrong += (s == 0 || s == 8) ? cnt_r[s] : 0;
            printf("  %-8s %s: pickups %d, toms %d\n", en_piece_name(r), pass ? "moves Off" : "recipe   ", extra, toms);
            if (wrong || tomwrong || (par[P_KPICK] ? extra < 20 : extra) || (par[P_ROLL] ? toms < 200 : toms)) {
                printf("FAIL %s %s: kick off its places %d, toms on 1 or 3 %d, pickups %d, toms %d\n", en_piece_name(r),
                       pass ? "Off" : "recipe", wrong, tomwrong, extra, toms);
                bad = 1;
            }
        }
    if (!bad)
        printf("kick moves: pickups at the phrase ends, toms off the kick, the Off drums as before\n");
    return bad;
}
