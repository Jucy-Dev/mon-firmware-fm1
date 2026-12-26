/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * SPIRALE — timbre NAPPE
 * ============================================================================================
 * Idée       Une montée qui ne finit jamais : l'escalier sans fin, en son.
 * Calcul     8 sinus à intervalle fixe montent ensemble. Leur volume suit une cloche, sin^2, sur l'échelle des
 *            hauteurs : celui qui sort en haut est déjà muet, un autre entre en bas. Au tour complet, chaque
 *            sinus prend la place du suivant, phase comprise.
 * Année      1964
 * Auteur     Roger Shepard ; Jean-Claude Risset pour la montée continue.
 * Source 1   Shepard tone : https://mathworld.wolfram.com/ShepardTone.html
 * Source 2   Shepard/Risset tones, université de Southampton :
 *            https://blog.soton.ac.uk/soundwaves/hearing-sounds/2-shepardrisset-tones/
 * Potard A   vitesse : à gauche ça descend, au milieu ça s'arrête, à droite ça monte
 * Potard B   brillance : la place de la cloche, sur 3 intervalles
 * Potard C   intervalle entre deux sinus : 0 = une octave, 127 = deux demi-tons
 * Sur FM-1   ~134 instructions par échantillon (estimation faite sur le Mac), 68 octets par voix. */

#define ALG_SN 8
typedef struct { uint32_t x, ph[ALG_SN]; int32_t a[ALG_SN]; } alg_spirale_t;
static void alg_spirale(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_spirale_t *s = st;
    int32_t v = in->p[0] - (64 << 8), k, sp = 192 - in->p[2] * 5 / 1016, a1[ALG_SN], lo = alg_lv(in->p[1]) * 48;
    uint32_t i, f, r = alg_ratio(sp), inc[ALG_SN], x = s->x;
    v = v > 512 ? v - 512 : v < -512 ? v + 512 : 0;     /* une vraie zone d'arrêt au milieu */
    s->x += (uint32_t)((v * (v < 0 ? -v : v)) >> 5);    /* +-3 intervalles par seconde */
    if (v > 0 && s->x < x) {                            /* un tour : chacun prend la place du suivant */
        for (k = ALG_SN - 1; k > 0; k--)
            s->ph[k] = s->ph[k - 1], s->a[k] = s->a[k - 1];
        s->a[0] = 0;
    } else if (v < 0 && s->x > x) {
        for (k = 0; k < ALG_SN - 1; k++)
            s->ph[k] = s->ph[k + 1], s->a[k] = s->a[k + 1];
        s->a[ALG_SN - 1] = 0;
    }
    f = alg_mul12(in->inc > 0x3FFFFFFFu ? 0x3FFFFFFFu : in->inc, alg_ratio(-3 * sp));
    {                                                   /* la position dans l'intervalle, entre deux 1/16 de demi-ton */
        uint32_t p = (s->x >> 16) * (uint32_t)sp, r0 = alg_ratio((int32_t)(p >> 16)), r1 = alg_ratio((int32_t)(p >> 16) + 1);
        f = alg_mul12(f, r0) + (f >> 16) * (((r1 - r0) * (p & 0xFFFFu)) >> 12);
    }
    for (k = 0; k < ALG_SN; k++) {
        int32_t u = (k << 16) + (int32_t)(s->x >> 16) - lo;                                 /* place sous la cloche, large de 5 */
        inc[k] = f;
        a1[k] = u <= 0 || u >= 5 << 16 || f > 0x68000000u ? 0 : (32767 - alg_cos((uint32_t)u * 13107u)) >> 4;       /* Q12 */
        f = f > 0x68000000u ? f : alg_mul12(f, r);
    }
    for (i = 0; i < n; i++)
        o[i] = 0;
    for (k = 0; k < ALG_SN; k++) {
        int32_t a = s->a[k] * 32, da = a1[k] - s->a[k];
        if (a || da)
            for (i = 0; i < n; i++, a += da, s->ph[k] += inc[k])
                o[i] += (sine_i(s->ph[k]) * (a >> 5)) >> 13;
        s->a[k] = a1[k];
    }
    for (i = 0; i < n; i++)
        o[i] = softclip(o[i]);
}
