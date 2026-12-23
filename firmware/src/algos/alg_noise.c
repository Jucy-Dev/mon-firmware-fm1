/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * NOISE — timbre CLASSIQUE (onde NOISE du moteur)
 * ============================================================================================
 * Idée       Du bruit blanc sculpté par le filtre : vent, vapeur, pluie.
 * Calcul     xorshift 32 bits, un tirage par échantillon et par voix. La phase avance quand même : le RING et les
 *            variantes s'en servent.
 * Année      2003
 * Auteur     George Marsaglia, pour le générateur de hasard.
 * Source 1   G. Marsaglia, « Xorshift RNGs », Journal of Statistical Software, 2003 :
 *            https://www.jstatsoft.org/article/view/v008i14
 * Potards    A CUTOFF, B RESO, C DRIVE : ceux du moteur
 * Sur FM-1   97 à 113 instructions par échantillon et par voix, chaîne comprise. */

static void sfx_osc_noise(voice_t *v, sfx_vx_t *x, int32_t *b, uint32_t n, uint32_t inc)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        b[i] = (int32_t)noise32(&x->nseed) >> 16;
    v->ph[0] += inc * n;
}
