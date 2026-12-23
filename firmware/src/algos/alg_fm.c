/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * FM — timbre CLASSIQUE (onde FM du moteur)
 * ============================================================================================
 * Idée       Une onde en fait vibrer une autre : cloches, tôles, métal.
 * Calcul     Deux opérateurs en modulation de phase : sin(2 pi f t + I sin(2 pi f RATIO t)). INDEX 0 .. 127 -> K
 *            = INDEX^2 x 10 (I max ~7,7 rad). L'enveloppe du filtre et la vélocité font descendre l'indice ;
 *            rampe sur le bloc, pas de clic.
 * Année      1967, publiée en 1973
 * Auteur     John Chowning (Stanford).
 * Source 1   Frequency modulation synthesis : https://en.wikipedia.org/wiki/Frequency_modulation_synthesis
 * Source 2   J. O. Smith, Spectral Audio Signal Processing : https://ccrma.stanford.edu/~jos/sasp/
 * Source 3   J. Chowning, « The Synthesis of Complex Audio Spectra by Means of Frequency Modulation », JAES 21,
 *            1973
 * Potards    A RATIO (16 rapports, 0,5 à 13), B INDEX, C RING : ceux du moteur
 * Sur FM-1   97 à 131 instructions par échantillon et par voix, chaîne comprise. Pas de rétroaction ici : voir
 *            alg_feedfm.c. */

static void sfx_osc_fm(const sfx_patch_t *pa, voice_t *v, sfx_vx_t *x, int32_t *b, uint32_t n, uint32_t inc, const vmod_t *m, int32_t env,
                       int32_t fe12)
{
    uint32_t ph = v->ph[0], i;
    uint32_t mph = v->ph[2], minc = sfx_scale_inc(inc, SFX_RATIO_Q12[pa->ratio]);
    int32_t idx = clamp(pa->index + ((m->shape - (64 << 8)) >> 8), 0, 127);
    int32_t k1 = idx * idx * 10, k0 = x->kprev;                              /* <= 161290 */
    int32_t vq = 128 * 127 - pa->accent * (127 - (int32_t)v->vel);          /* 0..16256 : l'accent */
    k1 = (k1 * (4096 - env * (4096 - fe12) / 127)) >> 12;                    /* l'enveloppe */
    k1 = (k1 * (vq >> 2)) >> 12;
    for (i = 0; i < n; i++) {
        int32_t k = k0 + (((k1 - k0) * (int32_t)i) >> CTL_LOG2);
        b[i] = sine_i(ph + (uint32_t)mul_wrap(sine_i(mph), k));
        mph += minc;
        ph += inc;
    }
    v->ph[2] = mph;
    x->kprev = k1;
    v->ph[0] = ph;
}
