/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * FOLD — timbre BRILLANT
 * ============================================================================================
 * Idée       L'inverse d'un filtre : on part d'un sinus et on replie ses sommets. Lourd dans le grave, grinçant
 *            quand on pousse.
 * Calcul     Repli doux = sin(g x), repli dur = triangle(g x), g de 1 à 13 ; 1/4 du sinus d'origine est gardé
 *            pour le poids. Forme simplifiée, pas le modèle du circuit.
 * Année      années 1970
 * Auteur     Don Buchla (module 259).
 * Source 1   F. Esqueda et al., modèles numériques de replieurs, 2017 (PDF) :
 *            https://acris.aalto.fi/ws/portalfiles/portal/16820117/esqueda_et_al_applsci_07_01328_v2_1.pdf
 * Source 2   The Buchla Archives, Timbre :
 *            https://www.buchlaarchives.com/blog/timbre-digital-nonlinear-waveshaping
 * Potard A   nombre de plis (gain g, 1 à 13)
 * Potard B   symétrie : décale l'onde, ajoute les harmoniques pairs
 * Potard C   dureté : plis ronds (sinus) à pointus (triangle)
 * Sur FM-1   ~55 instructions par échantillon, 12 octets par voix. Pas d'anti-repliement : propre dans le grave,
 *            sale au-dessus du do 6. */

typedef struct { uint32_t ph; int32_t dc, g; } alg_fold_t;
static void alg_fold(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_fold_t *s = st;
    int32_t a = alg_lv(in->p[0]), c = alg_lv(in->p[2]), g1 = 32768 + ((a * a) >> 12) * 96, g0 = s->g ? s->g : g1;
    uint32_t bias = (uint32_t)alg_lv(in->p[1]) << 18, i;                                    /* jusqu'à 1/4 de tour */
    for (i = 0; i < n; i++, s->ph += in->inc) {
        int32_t x = sine_i(s->ph), y, g = g0 + (g1 - g0) / 32 * (int32_t)i;
        uint32_t p = (uint32_t)mul_wrap(x, g) + bias;
        y = c < 4096 ? sine_i(p) : 0;
        if (c)
            y = alg_mix(y, osc_tri(p + ALG_QUART), c);
        o[i] = alg_dc(&s->dc, (y * 3 + x) >> 2);
    }
    s->g = g1;
}
