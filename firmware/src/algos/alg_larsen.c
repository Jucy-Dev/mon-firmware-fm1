/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * LARSEN — timbre METAL
 * ============================================================================================
 * Idée       Un micro trop près de son enceinte : le sifflement s'accroche, sature, et saute d'une harmonique à
 *            l'autre.
 * Calcul     Une boucle : retard d'une période, passe-bande, gain, saturation. Au-dessus de 1, le gain entretient
 *            l'harmonique la plus proche du filtre (J. O. Smith : « feedback howl »). Le passe-bande qui choisit
 *            l'harmonique et sa dérive sont maison.
 * Année      vers 1910
 * Auteur     Søren Larsen (l'effet) ; Julius O. Smith (la boucle guitare et ampli) ; choix de l'harmonique :
 *            maison.
 * Source 1   J. O. Smith, « Amplifier Feedback », Physical Audio Signal Processing :
 *            https://ccrma.stanford.edu/~jos/pasp05/Amplifier_Feedback.html
 * Source 2   Audio feedback : https://en.wikipedia.org/wiki/Audio_feedback
 * Potard A   harmonique qui accroche, 1 à 24
 * Potard B   gain : de l'accroche lente à la saturation dure
 * Potard C   micro qui bouge : le filtre dérive, le sifflement saute
 * Sur FM-1   ~74 instructions par échantillon (estimation faite sur le Mac), 1 048 octets par voix. */

#define ALG_LRN 512u                                    /* 86 Hz au plus grave ; une octave plus haut en dessous */
typedef struct { uint32_t w, lfo; int32_t seed, ic[2]; uint8_t full; int16_t d[ALG_LRN]; } alg_larsen_t;
/* l'harmonique visée, Q12 : HARMON. (1 à 24) et le micro qui bouge (l'accueil la dessine aussi) */
static int32_t alg_larsen_h(int32_t a, int32_t m, uint32_t lfo)
{
    int32_t h = 4096 + a * 23;
    h += ((h >> 6) * ((sine_i(lfo) >> 9) * m >> 12)) >> 1;                                  /* +-50 % */
    return h < 4096 ? 4096 : h;
}
static void alg_larsen(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_larsen_t *s = st;
    int32_t h, g = alg_lv(in->p[1]), m = alg_lv(in->p[2]), per, k, sh;
    uint32_t i, fc;
    tsvf_t c;
    per = (int32_t)(0xFFFFFFFFu / ((in->inc >> 8) | 1u));                                   /* une période, Q8 */
    while (per > (int32_t)(ALG_LRN - 3u) << 8)
        per /= 2;
    per = per < 512 ? 512 : per;
    if (!s->full) {                                     /* au 1er bloc : le souffle de la salle, d'où part le larsen */
        for (i = 0; i < ALG_LRN; i++)
            s->d[i] = (int16_t)(alg_n16(&s->seed) >> 5);
        s->full = 1;
    }
    s->lfo += (uint32_t)(60000 + m * 100) * n;          /* le micro va et vient : 0,6 à 5 Hz */
    h = alg_larsen_h(alg_lv(in->p[0]), m, s->lfo);
    fc = (0xFFFFFFFFu / (uint32_t)per) << 8;            /* la note réellement jouée, puis x h */
    fc = (fc >> 12) > 0x40000000u / (uint32_t)h ? 0x40000000u : alg_mul12(fc, (uint32_t)h); /* 11 kHz au plus */
    k = clamp((4915 << 12) / h, 300, 4915);             /* largeur ~1,2 fois l'écart entre deux harmoniques */
    sh = k >= 1200 ? 0 : 2;                             /* filtre étroit : il monte haut, on entre plus bas */
    alg_bp_at(&c, fc, k);
    g = 7400 + ((g * g) >> 9);                          /* gain de boucle Q12 : 1,8 (couvre les pertes entre deux harmoniques) .. 10 */
    g = g * 256 / (alg_cos(fc >> 1) >> 7);              /* la lecture entre deux échantillons mange l'aigu : on le rend */
    for (i = 0; i < n; i++) {
        uint32_t r = s->w - (uint32_t)(per >> 8);
        int32_t x0 = s->d[r & (ALG_LRN - 1u)], x1 = s->d[(r - 1u) & (ALG_LRN - 1u)], y;
        y = x0 + (((x1 - x0) * (per & 255)) >> 8);
        y = alg_sat((alg_bp(&c, y >> sh, s->ic) * k) >> (12 - sh));                         /* 1 au centre du filtre */
        y = softclip(clamp(((y * g) >> 12) + (alg_n16(&s->seed) >> 10), -65535, 65535));
        s->d[s->w & (ALG_LRN - 1u)] = (int16_t)y;
        s->w++;
        o[i] = y;
    }
}
