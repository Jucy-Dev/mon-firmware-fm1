/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * FEEDFM — timbre NUMERIQUE
 * ============================================================================================
 * Idée       Une FM à deux opérateurs dont le premier se module lui-même. Peu : une scie ; beaucoup : du bruit
 *            qui garde la note.
 * Calcul     y = sin(p + b (y1 + y2) / 2) : la moyenne des deux dernières valeurs calme la boucle ; y module
 *            ensuite le 2e opérateur. Une enveloppe interne (~50 ms) pousse b et l'indice à l'attaque.
 * Auteur     J. Chowning (la FM, 1973) ; N. Tomisawa, Yamaha (la rétroaction, brevet US 4 249 447).
 * Source 1   J. M. Chowning, « The Synthesis of Complex Audio Spectra by Means of Frequency Modulation », JAES
 *            21, 1973
 * Source 2   Brevet Yamaha qui décrit la rétroaction de Tomisawa : https://patents.google.com/patent/US5665929
 * Source 3   V. Lazzarini, J. Timoney, « Higher-Order Frequency Modulation Synthesis » :
 *            https://arxiv.org/pdf/2305.07909
 * Potard A   rétroaction, 0 à ~5 rad ; le chaos arrive vers 90
 * Potard B   rapport du modulateur, 0,5 à 8
 * Potard C   indice vers le 2e opérateur
 * Sur FM-1   ~45 instructions par échantillon, 24 octets par voix. */

typedef struct { uint32_t pm, pc; int32_t y1, y2, e, dc; } alg_fbfm_t;
static void alg_fbfm(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_fbfm_t *s = st;
    int32_t a = alg_lv(in->p[0]), c = alg_lv(in->p[2]), en, fb, ix;
    uint32_t i, im = alg_mul12(in->inc, alg_ratio((in->p[1] >> 8) * 6 - 192));              /* rapport 0,5 .. 8 */
    s->e -= s->e >> 6;                                  /* de 1 à 0 en ~50 ms */
    en = 2300 + ((s->e >> 12) * 1796 >> 12);            /* 1 à l'attaque, puis 0,56 */
    fb = ((a * a >> 12) * en >> 12) * 26;               /* Q17 : 131072 = un tour ; max 106000 = 5,1 rad */
    ix = (c * en >> 12) * 40;
    for (i = 0; i < n; i++) {
        int32_t y = sine_i(s->pm + (uint32_t)mul_wrap((s->y1 + s->y2) >> 1, fb));
        s->y2 = s->y1;
        s->y1 = y;
        o[i] = alg_dc(&s->dc, sine_i(s->pc + (uint32_t)mul_wrap(y, ix)));
        s->pm += im;
        s->pc += in->inc;
    }
}
static void alg_fbfm_on(void *st) { ((alg_fbfm_t *)st)->e = 1 << 24; }
