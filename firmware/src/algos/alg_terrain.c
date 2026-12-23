/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * TERRAIN — timbre BRILLANT
 * ============================================================================================
 * Idée       Un point tourne en ellipse sur un relief ; l'altitude est le son.
 * Calcul     Relief maison z = sin(x + sin y), sans bord ni saut. L'orbite a un rayon et deux vitesses ; son
 *            centre dérive tout seul.
 * Auteur     Y. Mitsuhashi (la méthode, 1982) ; relief : maison.
 * Source 1   Y. Mitsuhashi, « Audio Signal Synthesis by Functions of Two Variables », JAES 30, 1982
 * Source 2   C. Roads, The Computer Music Tutorial, MIT Press, 1996, « Wave terrain synthesis »
 * Potard A   rayon de l'orbite : plus de collines, plus d'harmoniques
 * Potard B   forme de l'orbite : rapport et désaccord des deux axes
 * Potard C   dérive du centre
 * Sur FM-1   ~63 instructions par échantillon (4 lectures de sinus), 20 octets par voix. */

typedef struct { uint32_t p1, p2, cx, cy; int32_t dc; } alg_terrain_t;
static void alg_terrain(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_terrain_t *s = st;
    int32_t r = 3000 + ((alg_lv(in->p[0]) * alg_lv(in->p[0])) >> 12) * 40, c = alg_lv(in->p[2]);
    uint32_t i, i2 = in->inc * (1u + (uint32_t)(in->p[1] >> 8) / 26u) + (((uint32_t)in->p[1] % 6656u) << 4);
    s->cx += (uint32_t)((c * c) >> 6) * 7u << 5;        /* le centre dérive : le timbre bouge tout seul */
    s->cy += (uint32_t)((c * c) >> 6) * 11u << 5;
    for (i = 0; i < n; i++) {
        uint32_t x = s->cx * 32u + (uint32_t)mul_wrap(alg_cos(s->p1), r), y = s->cy * 32u + (uint32_t)mul_wrap(sine_i(s->p2), r);
        o[i] = alg_dc(&s->dc, sine_i(x + (uint32_t)(sine_i(y) * 40000)));
        s->p1 += in->inc;
        s->p2 += i2;
    }
}
