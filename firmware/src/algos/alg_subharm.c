/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * SUBHARM — timbre NAPPE
 * ============================================================================================
 * Idée       La note divisée par 2, 3, 4, 5, 6 : un accord mineur lourd sous une seule touche.
 * Calcul     6 oscillateurs à note / d, du sinus à la scie (polyBLEP). Le mouvement éteint une voix, change son
 *            diviseur (2 à 12), puis la rallume : pas de clic.
 * Année      1930
 * Auteur     Friedrich Trautwein, puis Oskar Sala (Trautonium).
 * Source 1   Trautonium : https://en.wikipedia.org/wiki/Trautonium
 * Source 2   The Trautonium Project, Doepfer : https://doepfer.de/traut/traut_e.htm
 * Potard A   nombre de voix, 1 à 6
 * Potard B   sinus à scie
 * Potard C   mouvement des diviseurs
 * Sur FM-1   ~356 instructions par échantillon au pire, 68 octets par voix : ~5 voix. */

#define ALG_NSUB 6
typedef struct { int32_t seed, dc, am[ALG_NSUB]; uint32_t ph[ALG_NSUB]; uint8_t dv[ALG_NSUB], nx[ALG_NSUB]; } alg_sub_t;
static int32_t alg_sub_view[ALG_NSUB * 2];              /* pour la page : diviseur et volume de chaque voix */
static void alg_sub(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_sub_t *s = st;
    int32_t nv = 1 + (in->p[0] >> 8) / 22, c = alg_lv(in->p[1]), mv = alg_lv(in->p[2]), a0[ALG_NSUB];
    uint32_t i, j, inc[ALG_NSUB];
    if (mv && alg_u12(&s->seed) < 2 + (mv >> 7)) {      /* un changement toutes les ~0,1 à 1,5 s */
        j = (noise32(&s->seed) >> 16) % ALG_NSUB;
        s->nx[j] = (uint8_t)(2u + (noise32(&s->seed) >> 16) % 11u);
    }
    for (j = 0; j < ALG_NSUB; j++) {
        int32_t to = (int32_t)j < nv ? 4096 : 0;
        if (!s->dv[j])
            s->dv[j] = s->nx[j] = (uint8_t)(j + 1u);
        if (s->nx[j] != s->dv[j]) {                     /* s'éteint, puis change de diviseur : pas de clic */
            to = 0;
            if (s->am[j] < 40)
                s->dv[j] = s->nx[j];
        }
        a0[j] = s->am[j];
        s->am[j] += (to - s->am[j]) / 24;
        if (to && s->am[j] < 24)
            s->am[j] += 24;
        inc[j] = in->inc / s->dv[j];
        alg_sub_view[j * 2u] = s->dv[j];
        alg_sub_view[j * 2u + 1u] = s->am[j];
    }
    for (i = 0; i < n; i++) {
        int32_t y = 0;
        for (j = 0; j < ALG_NSUB; j++) {
            int32_t v, a = a0[j] + (((s->am[j] - a0[j]) * (int32_t)i) >> CTL_LOG2);
            if (a) {
                v = sine_i(s->ph[j]);
                if (c)
                    v = alg_mix(v, osc_saw(s->ph[j], inc[j]), c);
                y += (v * (a >> 2)) >> 12;
            }
            s->ph[j] += inc[j];
        }
        o[i] = alg_dc(&s->dc, softclip(clamp(y * 2, -65000, 65000)));
    }
}
