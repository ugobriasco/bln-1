/* SPDX-License-Identifier: GPL-3.0-only */
/* (BLN-1) the release recipes and the voices, as JSON, for the site's Sounds page (tools/make_sounds.py):
 *   {"params": {"chord", "pings", "bass", "kit"}: the voices' parameter numbers (amb_host's "expect parN"),
 *    "voices": {"chord", "pings", "bass", "kit"}: each layer's voice names, in ALGORITHM's order,
 *    "recipes": [{"name", "chord", "pings", "bass", "kit", "noise"}, ...] in recipe order}
 * Built against amb.c without EN_DUB1_RECIPES, so it reads the Berlin twelve. */
#include <stdio.h>
#include "amb.h"

void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { (void)st, (void)d1, (void)d2; }

static void names(const char *key, const char *const *n, int count, const char *sep)
{
    int i;
    printf("    \"%s\": [", key);
    for (i = 0; i < count; i++)
        printf("%s\"%s\"", i ? ", " : "", n[i]);
    printf("]%s\n", sep);
}

int main(void)
{
    static int16_t par[P_NPARAMS];
    uint16_t pool;
    int i;
    printf("{\n  \"params\": {\"chord\": %d, \"pings\": %d, \"bass\": %d, \"kit\": %d},\n  \"voices\": {\n",
           P_CVOICE, P_PVOICE, P_BVOICE, P_KIT);
    names("chord", EN_CV_NAME, EN_NCV, ",");
    names("pings", EN_PV_NAME, EN_PV_N, ",");
    names("bass", EN_BV_NAME, EN_NBV, ",");
    names("kit", EN_KIT_NAME, EN_NKIT, "");
    printf("  },\n  \"recipes\": [\n");
    for (i = 0; i < EN_NRECIPES; i++) {
        en_piece(i, par, &pool);
        printf("    {\"name\": \"%s\", \"chord\": \"%s\", \"pings\": \"%s\", \"bass\": \"%s\", \"kit\": \"%s\", "
               "\"noise\": \"%s\"}%s\n", en_piece_name(i), EN_CV_NAME[par[P_CVOICE]], EN_PV_NAME[en_pv_live(par[P_PVOICE]) - EN_PV_FIRST],
               EN_BV_NAME[par[P_BVOICE]], EN_KIT_NAME[par[P_KIT]], EN_NCHAR_NAME[par[P_NCHAR]],
               i + 1 < EN_NRECIPES ? "," : "");
    }
    printf("  ]\n}\n");
    return 0;
}
