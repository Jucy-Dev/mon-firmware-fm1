/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * FBAM — timbre NUMERIQUE
 * ============================================================================================
 * Idée       Un cosinus dont le volume est modulé par sa propre sortie : rond et chaud, puis ça déraille.
 * Calcul     y[n] = cos(w n) (1 + b y[n - D]). Stable jusqu'à b ~ 2 (éq. 24 de l'article) ; A va jusqu'à 2,6, une
 *            saturation retient la boucle.
 * Année      2011
 * Auteur     Jari Kleimola, Victor Lazzarini, Vesa Välimäki, Joseph Timoney.
 * Source 1   J. Kleimola et al., « Feedback Amplitude Modulation Synthesis », 2011 (PDF) :
 *            https://mural.maynoothuniversity.ie/4193/1/VL_feedback.pdf
 * Potard A   boucle b, 0 à 2,6
 * Potard B   retard D de la boucle, 1 à 64 échantillons (« nonunitary delays » de l'article)
 * Potard C   part multipliée par un 2e cosinus, 7 fois plus haut (variante hétérodyne)
 * Sur FM-1   ~95 instructions par échantillon, 144 octets par voix. Au-delà de b = 1,5 le repliement est fort :
 *            voulu. */

typedef struct { uint32_t p1, p2; int32_t dc; uint32_t w; int16_t dl[64]; } alg_fbam_t;
static void alg_fbam(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_fbam_t *s = st;
    int32_t be = (alg_lv(in->p[0]) * 26) / 10, c = alg_lv(in->p[2]), g;
    uint32_t i, d = 1u + ((uint32_t)in->p[1] >> 8) / 2u, i2 = in->inc * 7u;
    g = 4096 * 4096 / (4096 + be);                      /* compense la crête qui monte avec B */
    for (i = 0; i < n; i++) {
        int32_t fb = s->dl[(s->w - d) & 63u], x = alg_cos(s->p1), y;                        /* fb : Q12 (+-8) */
        y = (x * ((4096 + ((be * fb) >> 12)) >> 3)) >> 12;                                  /* Q12 */
        y = softclip(clamp(y, -32000, 32000)) ;                                             /* retient la boucle */
        s->dl[s->w & 63u] = (int16_t)y;
        s->w++;
        y = softclip((y * g) >> 10);
        if (c)
            y = alg_mix(y, (y * alg_cos(s->p2)) >> 15, c);
        o[i] = alg_dc(&s->dc, y);
        s->p1 += in->inc;
        s->p2 += i2;
    }
}
