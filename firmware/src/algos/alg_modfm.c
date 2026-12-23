/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * MODFM — timbre BRILLANT
 * ============================================================================================
 * Idée       Une FM lisse : les harmoniques montent toutes ensemble, sans creux ni retournement.
 * Calcul     y = exp(k cos(wm) - k) cos(wc) : les bandes suivent des fonctions de Bessel modifiées, toujours
 *            positives. L'exponentielle est lue dans une table.
 * Année      2010
 * Auteur     Victor Lazzarini et Joseph Timoney.
 * Source 1   V. Lazzarini, J. Timoney, « Theory and Practice of Modified Frequency Modulation Synthesis », JAES
 *            58, 2010 (PDF) : https://mural.maynoothuniversity.ie/4697/1/JAES_V58_6_PG459hirez.pdf
 * Potard A   rapport de la porteuse, 0,5 à 7,5
 * Potard B   indice k, 0 à 16
 * Potard C   désaccord de la porteuse : cloche
 * Sur FM-1   ~55 instructions par échantillon, 12 octets par voix. */

typedef struct { uint32_t pc, pm; int32_t dc; } alg_modfm_t;
static void alg_modfm(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_modfm_t *s = st;
    int32_t k = (alg_lv(in->p[1]) * alg_lv(in->p[1])) >> 10;                                /* k 0 .. 16 (Q10) */
    uint32_t i, r = 2048u * (1u + (uint32_t)(in->p[0] >> 8) / 9u) + (uint32_t)alg_lv(in->p[2]) / 4u;
    uint32_t im = in->inc, ic = alg_mul12(in->inc, r > 65535u ? 65535u : r);
    for (i = 0; i < n; i++) {
        int32_t e = ((32767 - alg_cos(s->pm)) >> 2) * (k >> 2) >> 9;                        /* k (1 - cos), Q12 */
        o[i] = alg_dc(&s->dc, (alg_exp(e) * alg_cos(s->pc)) >> 15);
        s->pm += im;
        s->pc += ic;
    }
}
