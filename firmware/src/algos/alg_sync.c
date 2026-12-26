/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * SYNC — timbre BRILLANT
 * ============================================================================================
 * Idée       Une onde forcée de redémarrer par une autre : le lead qui déchire.
 * Calcul     L'esclave lit la phase du maître x a, modulo 1 : à chaque tour du maître, elle repart de zéro (éq.
 *            22). La hauteur du saut, partie décimale de a, est corrigée par un polyBLEP (éq. 21), comme les
 *            sauts propres de la scie. Le fondu vers le sinus et la 2e esclave sont maison.
 * Année      années 1970 ; calcul de 2010
 * Auteur     inventeur non trouvé ; calcul : Jari Kleimola, Victor Lazzarini, Joseph Timoney, Vesa Välimäki.
 * Source 1   J. Kleimola et al., « Phaseshaping Oscillator Algorithms for Musical Sound Synthesis », SMC, 2010
 *            (PDF) : https://mural.maynoothuniversity.ie/4100/1/SMC2010.pdf
 * Source 2   Oscillator sync : https://en.wikipedia.org/wiki/Oscillator_sync
 * Potard A   tension : l'esclave, de x 1 à x 8
 * Potard B   rond : de la scie au sinus coupé
 * Potard C   écart : une 2e esclave, jusqu'à x 1,5 plus haut
 * Sur FM-1   ~139 instructions par échantillon (estimation faite sur le Mac), 8 octets par voix. */

typedef struct { uint32_t ph; int32_t dc; } alg_sync_t;
/* une esclave : a = rapport Q12, si = son incrément, e = là où le maître la coupe (1 .. 4096), q = la hauteur du sinus à cet endroit */
static inline int32_t alg_sync_y(uint32_t m, uint32_t inc, uint32_t a, uint32_t si, int32_t e, int32_t q, int32_t rond)
{
    uint32_t p = alg_mul12(m, a), left = 0u - m;
    int32_t edge = m < inc || left < inc ? blep(m, inc) : 0, y;
    y = (int32_t)(p >> 16) - 32768 - ((edge * e) >> 12);
    if (m >= inc && !(left < inc && 0u - p >= alg_mul12(left, a)))                          /* ses sauts à elle, pas celui du maître */
        y -= blep(p, si);
    return rond ? alg_mix(y, sine_i(p) - (((edge >> 1) * q) >> 15), rond) : y;
}
static void alg_sync(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_sync_t *s = st;
    uint32_t i, inc = in->inc > 0x0FFFFFFFu ? 0x0FFFFFFFu : in->inc, a = alg_ratio((in->p[0] * 9) >> 9), a2, i1, i2;
    int32_t rond = alg_lv(in->p[1]), c = alg_lv(in->p[2]), e1, e2, q1, q2;
    a = a < 4096u ? 4096u : a;
    a2 = a + ((a * (uint32_t)c) >> 13);
    i1 = alg_mul12(inc, a);
    i2 = alg_mul12(inc, a2);
    e1 = (int32_t)((a - 1u) & 4095u) + 1;
    e2 = (int32_t)((a2 - 1u) & 4095u) + 1;
    q1 = sine_i((uint32_t)e1 << 20);
    q2 = sine_i((uint32_t)e2 << 20);
    for (i = 0; i < n; i++, s->ph += inc) {
        int32_t y = alg_sync_y(s->ph, inc, a, i1, e1, q1, rond);
        if (c)                                          /* la 2e entre en fondu sur le début du potard */
            y = alg_mix(y, alg_sync_y(s->ph, inc, a2, i2, e2, q2, rond), c > 512 ? 2048 : c * 4);
        o[i] = alg_dc(&s->dc, y);
    }
}
