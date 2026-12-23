/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * DSF — timbre BRILLANT
 * ============================================================================================
 * Idée       Une infinité d'harmoniques en une seule formule. Très droit, très brillant ; cloche hors des
 *            rapports entiers.
 * Calcul     somme des a^k sin(t + k b) = (sin t - a sin(t - b)) / (1 + a^2 - 2 a cos b). Le dénominateur s'écrit
 *            (1 - a)^2 (1 + x^2) : une table de 1 / (1 + x^2) remplace la division.
 * Année      1976
 * Auteur     James A. Moorer (Stanford).
 * Source 1   J. A. Moorer, « The Synthesis of Complex Audio Spectra by Means of Discrete Summation Formulae »,
 *            1976 : https://ccrma.stanford.edu/papers/view/2790
 * Source 2   G. Scavone, McGill, Discrete Summation Formulae :
 *            https://caml.music.mcgill.ca/~gary/307/week8/node11.html
 * Potard A   écart b entre les harmoniques, x 0,25 à x 4,2
 * Potard B   brillance a, 0 à 0,935
 * Potard C   battement : décale l'écart d'un nombre fixe de Hz
 * Sur FM-1   ~82 instructions par échantillon, 12 octets par voix. Somme infinie : replie dans l'aigu. */

typedef struct { uint32_t p, b2; int32_t dc; } alg_dsf_t;
static void alg_dsf(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_dsf_t *s = st;
    int32_t a = (alg_lv(in->p[1]) * 3830) >> 12, u = 4096 - a, sq = 2048 + a / 2, k, w, g;  /* a : 0 .. 0,935 */
    uint32_t i, r = 1024u + (uint32_t)(in->p[0] >> 8) * 128u, bi;
    for (k = 0; k < 4; k++)
        sq = (sq + a * 4096 / sq) / 2;                  /* racine de a (Newton) */
    w = 2 * sq * 256 / u;                               /* x maximal, Q8 (<= 31) */
    g = 16 * 4096 / u;                                  /* 1 / (1 - a), Q4 */
    bi = alg_mul12(in->inc, r) + (uint32_t)alg_lv(in->p[2]) * 160u;                         /* C : battement en Hz fixes */
    for (i = 0; i < n; i++) {
        uint32_t b = s->b2 * 2u;
        int32_t l = alg_lor((sine_i(s->b2) >> 3) * w >> 8), nu = sine_i(s->p) - ((a * sine_i(s->p - b)) >> 12);
        int32_t t = ((nu >> 2) * l) >> 7;               /* Q21 */
        o[i] = alg_dc(&s->dc, alg_sat(clamp(t >> 4, -120000, 120000) * g >> 6));
        s->p += in->inc;
        s->b2 += bi / 2u;
    }
}
