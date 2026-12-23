/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * BANDES — timbre METAL
 * ============================================================================================
 * Idée       Verre, barre ou bol tibétain, frappé ou frotté.
 * Calcul     Une ligne à retard et un passe-bande par mode du matériau (4 modes, 512 échantillons en tout).
 *            L'archet est un frottement en 1 / (1 + x^2), forme simplifiée maison.
 * Auteur     G. Essl et P. R. Cook.
 * Source 1   G. Essl, P. R. Cook, « Banded Waveguides: Towards Physical Modeling of Bowed Bar Percussion
 *            Instruments », ICMC 1999
 * Source 2   Banded waveguide synthesis : https://en.wikipedia.org/wiki/Banded_waveguide_synthesis
 * Potard A   matière : barre, verre, bol, impossible
 * Potard B   tenue
 * Potard C   archet : 0 = frappé
 * Sur FM-1   ~285 instructions par échantillon, 1 120 octets par voix (mémoire partagée avec COMB) : ~6 voix.
 *            Note trop grave : jouée une octave plus haut. */

static const uint16_t ALG_BW_R[4][4] = {{4096, 11289, 22134, 36590},   /* barre libre : 1, 2,756, 5,404, 8,933 */
                                        {4096, 9503, 17408, 27156},    /* verre : 1, 2,32, 4,25, 6,63 */
                                        {4096, 4116, 12206, 23363},    /* bol : 1 et 1,005 (battement), 2,98, 5,70 */
                                        {4096, 5793, 7905, 11100}};    /* impossible : 1, 1,41, 1,93, 2,71 */
typedef struct { int32_t seed, sum, dc, y1[4], y2[4], x1[4], x2[4]; uint32_t w[4]; uint8_t full; int16_t d[512]; } alg_band_t;
static void alg_band(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_band_t *s = st;
    const uint16_t *ra = ALG_BW_R[in->p[0] >> 13];
    int32_t len[4], fr[4], a1[4], tot, dec = 4096 - alg_lv(in->p[1]), bow = alg_lv(in->p[2]), g;
    uint32_t off[4], i, k, inc = in->inc;
    const int32_t r2 = 15400, bg = (16384 - 15400) / 2;                                     /* rayon^2 du passe-bande, Q14 */
    do {                                                /* trop grave pour 512 échantillons : une octave plus haut */
        tot = 0;
        for (k = 0; k < 4; k++) {
            int32_t p8 = (int32_t)(0xFFFFFFFFu / ((alg_mul12(inc > 0x07FFFFFFu ? 0x07FFFFFFu : inc, ra[k]) >> 8) | 1u));
            p8 = p8 < 3 * 256 ? 3 * 256 : p8;
            off[k] = (uint32_t)tot;
            len[k] = (p8 >> 8) + 2;
            fr[k] = p8 & 255;
            tot += len[k];
        }
        if (tot > 512)
            inc *= 2u;
    } while (tot > 512);
    g = 32600 - ((dec * dec) >> 11);
    for (k = 0; k < 4; k++) {
        uint32_t wi = alg_mul12(inc > 0x07FFFFFFu ? 0x07FFFFFFu : inc, ra[k]);
        a1[k] = wi >= 0x70000000u ? 0 : (alg_cos(wi) * 31784) >> 15;   /* (1 + r^2) cos w, Q14 : sommet pile sur w */
        s->w[k] %= (uint32_t)len[k];
    }
    if (!s->full) {                                     /* le coup : un peu de bruit dans chaque ligne */
        for (i = 0; i < (uint32_t)tot; i++)
            s->d[i] = (int16_t)(bow > 400 ? alg_n16(&s->seed) >> 6 : alg_n16(&s->seed) >> 1);
        s->full = 1;
    }
    for (i = 0; i < n; i++) {
        int32_t ex = 0, y = 0;
        if (bow && in->gate) {                          /* archet : la force dépend de la vitesse relative */
            int32_t dv = ((bow * 5) >> 1) - s->sum;
            ex = (dv * (alg_lor(clamp(dv, -30000, 30000) * 3) >> 3)) >> 12;
            ex += (alg_n16(&s->seed) * (bow >> 6)) >> 15;
        }
        for (k = 0; k < 4; k++) {
            int16_t *d = s->d + off[k];
            uint32_t w = s->w[k], r = w + 2u >= (uint32_t)len[k] ? w + 2u - (uint32_t)len[k] : w + 2u, q = r ? r - 1u : (uint32_t)len[k] - 1u;
            int32_t x = d[r] + (((d[q] - d[r]) * fr[k]) >> 8), v;
            x = clamp(((x * g) >> 15) + ex, -32767, 32767);
            v = (a1[k] * (s->y1[k] >> 1) - r2 * (s->y2[k] >> 1) + bg * ((x - s->x2[k]) >> 1)) >> 13;
            v = alg_sat(v);
            s->x2[k] = s->x1[k];
            s->x1[k] = x;
            s->y2[k] = s->y1[k];
            s->y1[k] = v;
            d[w] = (int16_t)v;
            s->w[k] = w + 1u >= (uint32_t)len[k] ? 0 : w + 1u;
            y += v;
        }
        s->sum = clamp(y, -60000, 60000);
        o[i] = alg_dc(&s->dc, alg_sat(y * 2));
    }
}
