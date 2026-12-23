/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * ACID — timbre CLASSIQUE (ondes SAW et SQR du moteur)
 * ============================================================================================
 * Idée       Une scie ou un carré dans un filtre qui couine : l'acid, et les cris avec le filtre passe-bande.
 * Calcul     Ondes limitées en bande par polyBLEP. Tout le caractère vient après, dans eng_sfx.c : filtre 24 dB
 *            résonant poussé dans la saturation, et ses variantes (WOW, GROWL, VOWEL...).
 * Année      1981
 * Auteur     Tadao Kikumoto (Roland), pour la TB-303.
 * Source 1   Roland TB-303 : https://en.wikipedia.org/wiki/Roland_TB-303
 * Source 2   V. Välimäki, A. Huovilainen, « Antialiasing Oscillators in Subtractive Synthesis », IEEE Signal
 *            Processing Magazine, 2007
 * Potards    A CUTOFF, B RESO, C DRIVE : ceux du moteur
 * Sur FM-1   90 à 156 instructions par échantillon et par voix, chaîne comprise. */

static void sfx_osc_saw(voice_t *v, int32_t *b, uint32_t n, uint32_t inc)
{
    uint32_t ph = v->ph[0], i;
    for (i = 0; i < n; i++, ph += inc)
        b[i] = osc_saw(ph, inc);
    v->ph[0] = ph;
}

static void sfx_osc_sqr(voice_t *v, int32_t *b, uint32_t n, uint32_t inc)
{
    uint32_t ph = v->ph[0], i;
    for (i = 0; i < n; i++, ph += inc)
        b[i] = osc_pulse(ph, inc, 0x80000000u);
    v->ph[0] = ph;
}
