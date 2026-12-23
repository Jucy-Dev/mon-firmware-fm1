/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * LORENZ — timbre NAPPE
 * ============================================================================================
 * Idée       Un papillon chaotique pilote toute la nappe : elle respire et ne boucle jamais.
 * Calcul     Équations de Lorenz intégrées LENTEMENT, une fois par bloc et par piste. X ouvre un filtre, Y
 *            déplace le poids entre 5 scies désaccordées, Z est offert à la réverbération.
 * Année      1963
 * Auteur     Edward Lorenz (météorologue, MIT).
 * Source 1   E. Lorenz, « Deterministic Nonperiodic Flow », Journal of the Atmospheric Sciences 20, 1963
 * Source 2   Lorenz system : https://en.wikipedia.org/wiki/Lorenz_system
 * Potard A   vitesse : un tour en ~18 s à ~0,5 s
 * Potard B   profondeur de la modulation
 * Potard C   désaccord des scies
 * Sur FM-1   ~244 instructions par échantillon, 64 octets par voix : ~7 voix. L'état du système est commun à la
 *            piste. */

static struct { int32_t x, y, z; } alg_lz = {3 << 20, 5 << 20, 20 << 20};                 /* Q20 */
static void alg_lz_tick(const int32_t *p)
{
    int32_t v = p[0] >> 8, dt = 2 + v * v / 200, x = alg_lz.x >> 12, y = alg_lz.y >> 12, z = alg_lz.z >> 12;             /* Q8 */
    alg_lz.x += (10 * (y - x) * dt) >> 4;               /* Q8 x Q16 = Q24 -> Q20 */
    alg_lz.y += ((((x * ((28 * 256 - z) >> 2)) >> 6) - y) * dt) >> 4;
    alg_lz.z += ((((x * (y >> 2)) >> 6) - z * 8 / 3) * dt) >> 4;
}
typedef struct { int32_t seed, ic[2], ic2[2], w[5]; uint32_t ph[6]; } alg_lpad_t;
static void alg_lpad(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    static const int16_t det[5] = {-100, 61, 0, -37, 100};
    alg_lpad_t *s = st;
    int32_t dep = alg_lv(in->p[1]), de = alg_lv(in->p[2]), w0[5], x = alg_lz.x >> 12, y = alg_lz.y >> 12;
    uint32_t i, j, inc[5];
    tsvf_t c;
    tsvf_coef_k(&c, 13500 + ((clamp(x, -5400, 5400) * dep) >> 11) + (int32_t)(in->inc >> 16), 3000 - (dep >> 1));
    for (j = 0; j < 5; j++) {                           /* une bosse de volume qui glisse d'une scie à l'autre avec Y */
        int32_t t = 4096 - dep + ((alg_lor(((y - ((int32_t)j - 2) * 2200) * 3) / 2) * (dep >> 2)) >> 13);
        w0[j] = s->w[j];
        s->w[j] += (t - s->w[j]) >> 3;
        inc[j] = alg_mul12(in->inc, (uint32_t)(4096 + ((det[j] * de) >> 12)));
    }
    for (i = 0; i < n; i++) {
        int32_t v = 0;
        for (j = 0; j < 5; j++) {
            v += (osc_saw(s->ph[j], inc[j]) * ((w0[j] + (((s->w[j] - w0[j]) * (int32_t)i) >> CTL_LOG2)) >> 2)) >> 12;
            s->ph[j] += inc[j];
        }
        v = tsvf_lp(&c, v, &s->ic[0], &s->ic[1]);
        v += sine_i(s->ph[5]) >> 2;                     /* une octave dessous, fixe : le poids */
        s->ph[5] += in->inc / 2u;
        o[i] = softclip(clamp(v, -65000, 65000));
    }
}
