/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * KARPLUS — timbre METAL
 * ============================================================================================
 * Idée       Une corde : du bruit qui tourne en rond et s'use. On peut la casser en caisse claire ou la faire
 *            glitcher.
 * Calcul     Une ligne à retard relue avec la moyenne de deux voisins. Version percussion : le signe est tiré au
 *            sort. Mutation (maison) : la tête de lecture saute ailleurs dans la corde.
 * Année      1983
 * Auteur     Kevin Karplus et Alex Strong.
 * Source 1   Karplus-Strong string synthesis :
 *            https://en.wikipedia.org/wiki/Karplus%E2%80%93Strong_string_synthesis
 * Source 2   J. O. Smith, « The Karplus-Strong Algorithm » :
 *            https://ccrma.stanford.edu/~jos/pasp/Karplus_Strong_Algorithms.html
 * Potard A   casse : part d'inversions de signe
 * Potard B   tenue
 * Potard C   mutation : sauts de la tête de lecture
 * Sur FM-1   ~46 instructions par échantillon, 1 044 octets par voix (mémoire partagée avec COMB). 86 Hz au plus
 *            grave. */

#define ALG_KN 512u                                    /* 86 Hz au plus grave ; une octave plus haut en dessous */
typedef struct { uint32_t w; int32_t seed, jump, lp; uint8_t full; int16_t d[ALG_KN]; } alg_ks_t;
static void alg_ks(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_ks_t *s = st;
    int32_t a = alg_lv(in->p[0]), inv = (a * a) >> 13, m = alg_lv(in->p[2]), per, g, br;
    uint32_t i;
    per = (int32_t)(0xFFFFFFFFu / ((in->inc >> 8) | 1u)) - 128;                             /* période en Q8, - 1/2 */
    while (per > (int32_t)(ALG_KN - 3u) << 8)
        per /= 2;
    if (!s->full) {                                     /* au 1er bloc : la corde est remplie de bruit (512 tirages) */
        for (i = 0; i < ALG_KN; i++)
            s->d[i] = (int16_t)((alg_n16(&s->seed) * 7) >> 3);
        s->full = 1;
    }
    g = 32768 - ((4096 - alg_lv(in->p[1])) * (4096 - alg_lv(in->p[1])) >> 12);              /* gain de boucle Q15 */
    br = 128 - (in->p[1] >> 9);                         /* moyenne pondérée : 128 = 1/2 (éteint vite) .. 65 (tient) */
    if (m && alg_u12(&s->seed) < (m >> 3))
        s->jump = (alg_n16(&s->seed) * (per >> 9)) >> 15;
    else if (m && alg_u12(&s->seed) < 200)
        s->jump = 0;
    if (!m)
        s->jump = 0;
    per = clamp(per + s->jump * 256, 512, (int32_t)(ALG_KN - 3u) << 8);
    for (i = 0; i < n; i++) {
        uint32_t r = s->w - (uint32_t)(per >> 8);
        int32_t x0 = s->d[r & (ALG_KN - 1u)], x1 = s->d[(r - 1u) & (ALG_KN - 1u)], y;
        y = x0 + (((x1 - x0) * (per & 255)) >> 8);
        s->lp += ((y - s->lp) * (256 - br)) >> 8;
        y = (s->lp * g) >> 15;
        if (inv && alg_u12(&s->seed) < inv)
            y = -y;
        s->d[s->w & (ALG_KN - 1u)] = (int16_t)alg_sat(y);
        s->w++;
        o[i] = alg_sat(y + (y >> 1));
    }
}
