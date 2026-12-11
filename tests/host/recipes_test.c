/* SPDX-License-Identifier: GPL-3.0-only */
/* (BLN-1, 2026-12-11) the release's recipes (the Berlin twelve, as the FM-1 and the emulator have them): every value in
 * its parameter's range. One out of range (Hart's Punch at 65, 0.0.6) made every save holding that piece unreadable:
 * the FM-1 then read the save before it, an older release's sound */
#include <stdio.h>
#include "amb.h"
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st, (void)d1, (void)d2; }
int main(void)
{
    int16_t par[P_NPARAMS];
    uint16_t pool;
    int r, i, bad = 0;
    for (r = 0; r < EN_NRECIPES; r++) {
        en_piece(r, par, &pool);
        for (i = 0; i < P_NPARAMS; i++) {
            const en_param_t *p = en_param_info(i);
            if (par[i] < p->lo || par[i] > p->hi) {
                printf("FAIL recipe %d %s: %s (par %d) %d not in %d..%d\n", r, en_piece_name(r), p->name, i, par[i],
                       p->lo, p->hi);
                bad = 1;
            }
        }
    }
    if (!bad)
        printf("recipes: %d, every value in range\n", EN_NRECIPES);
    return bad;
}
