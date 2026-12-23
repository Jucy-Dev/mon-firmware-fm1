/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * WALSH — timbre NUMERIQUE
 * ============================================================================================
 * Idée       Comme une somme de sinus, mais avec des ondes carrées à deux valeurs. Creux, rêche, primitif.
 * Calcul     16 poids (une bosse autour de la fonction n° A) sont transformés en 16 marches par une transformée
 *            de Hadamard rapide, une fois par bloc ; chaque marche est étalée sur un échantillon.
 * Année      1923, en musique dès 1973
 * Auteur     Joseph L. Walsh (les fonctions) ; Bernard Hutchins (la synthèse).
 * Source 1   B. Hutchins, « Experimental Electronic Music Devices Employing Walsh Functions », JAES 21, 1973 :
 *            https://www.aes.org/e-lib/browse.cfm?elib=1940
 * Source 2   J. D. Tillman, Exploring Walsh Functions : https://till.com/articles/walsh/
 * Potard A   numéro de la fonction au centre de la bosse, 1 à 15
 * Potard B   largeur de la bosse
 * Potard C   danse : la bosse oscille toute seule
 * Sur FM-1   ~64 instructions par échantillon, 48 octets par voix : 64 additions par bloc, aucune multiplication
 *            par marche. */

typedef struct { uint32_t ph, mv; int32_t dc; int16_t old[16]; uint8_t init; } alg_walsh_t;
static void alg_walsh(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_walsh_t *s = st;
    int32_t w[16], ce = in->p[0] >> 3, wi = 200 + (in->p[1] >> 4), c = alg_lv(in->p[2]), sum = 256;
    uint32_t i, j, h, sinc = in->inc > 0x07FFFFFFu ? 0x7FFFFFF0u : in->inc << 4, r = alg_step_r(sinc);
    s->mv += alg_mul12(0x00400000u, (uint32_t)c * 2u);
    for (i = 0; i < 16; i++) {                          /* une bosse de poids autour de la fonction n° A, largeur B */
        int32_t d = (int32_t)i * 256 - 256 - ce + ((sine_i(s->mv + (i << 29)) * c) >> 17), a = d < 0 ? -d : d;
        a = a >= wi * 4 ? 0 : 1024 - a * 256 / wi;
        j = i ^ (i >> 1);                               /* ordre de séquence : code de Gray, bits retournés */
        j = (j >> 3) | ((j >> 1) & 2u) | ((j << 1) & 4u) | ((j << 3) & 8u);
        w[j] = i ? a : 0;                               /* la fonction 0 (continu) est exclue */
        sum += i ? a : 0;
    }
    for (h = 1; h < 16; h *= 2)
        for (i = 0; i < 16; i += h * 2)
            for (j = i; j < i + h; j++) {
                int32_t a = w[j], b = w[j + h];
                w[j] = a + b;
                w[j + h] = a - b;
            }
    for (i = 0; i < 16; i++) {
        w[i] = alg_sat(w[i] * (30000 * 16 / sum) / 16);
        if (!s->init)
            s->old[i] = (int16_t)w[i];
    }
    s->init = 1;
    for (i = 0; i < n; i++, s->ph += in->inc) {
        uint32_t a = s->ph >> 28, b = (a + 15u) & 15u, f = s->ph << 4;
        int32_t ya = s->old[a] + (((w[a] - s->old[a]) * (int32_t)i) >> CTL_LOG2);
        int32_t yb = s->old[b] + (((w[b] - s->old[b]) * (int32_t)i) >> CTL_LOG2);
        o[i] = alg_dc(&s->dc, alg_step(yb, ya, f, sinc, r));
    }
    for (i = 0; i < 16; i++)
        s->old[i] = (int16_t)w[i];
}
