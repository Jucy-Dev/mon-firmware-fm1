/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * CROISEE — timbre VOIX
 * ============================================================================================
 * Idée       Synthèse croisée : une voix qu'on n'entend jamais sculpte du vent, du métal ou du feu.
 * Calcul     8 filtres mesurent l'enveloppe d'une voix, 8 autres l'appliquent à une matière (vocodeur à canaux).
 *            La voix est calculée ici : deux formants par impulsion 1 / (1 + x^2) fois un cosinus (PAF de M.
 *            Puckette). Pas de FFT : trop chère sur le FM-1.
 * Auteur     H. Dudley (le vocodeur, 1939) ; M. Puckette (la voix PAF, 1995).
 * Source 1   J. O. Smith, Spectral Audio Signal Processing, « Dudley's Channel Vocoder » :
 *            https://ccrma.stanford.edu/~jos/sasp/Dudley_s_Channel_Vocoder.html
 * Source 2   M. Puckette, « Formant-Based Audio Synthesis Using Nonlinear Distortion », JAES 43, 1995 :
 *            https://musicallyembodiedml.github.io/assets/pdf/paf.pdf
 * Source 3   G. Peterson, H. Barney, « Control Methods Used in a Study of the Vowels », JASA 24, 1952 (les
 *            formants)
 * Potard A   voyelle : ou, o, a, é, i
 * Potard B   netteté des bandes
 * Potard C   matière : vent, métal qui grince (64), feu
 * Sur FM-1   ~695 instructions par échantillon, 192 octets par voix : ~3 voix. */

/* Voyelles (F1 F2 F3 en Hz, moyennes d'homme arrondies : Peterson et Barney, JASA 24, 1952) : OU O A E I */
static const int16_t ALG_VOW[5][3] = {{300, 870, 2240}, {570, 840, 2410}, {730, 1090, 2440}, {530, 1840, 2480},
                                      {270, 2290, 3010}};
/* formant k de la voyelle a (Q12), décalé de shift (Q12, 4096 = x 1), en incrément de phase (97391 = 2^32 / FS) */
static uint32_t alg_formant(int32_t a, uint32_t k, int32_t shift)
{
    int32_t x = a * 4, i = clamp(x >> 12, 0, 3), hz = alg_mix(ALG_VOW[i][k], ALG_VOW[i + 1][k], x - i * 4096);
    hz = clamp((hz * shift) >> 12, 40, 15000);
    return (uint32_t)hz * (uint32_t)(4294967296.0 / FS);
}

/* ---- la voix : PAF, deux formants */
typedef struct { uint32_t ph; int32_t half, dc; } alg_paf_t;
static void alg_paf(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_paf_t *s = st;
    int32_t sh = 2048 + alg_lv(in->p[2]) * 2, bw = 40 + ((alg_lv(in->p[1]) * alg_lv(in->p[1])) >> 13), fr[2], w;
    uint32_t i, k, h[2];
    for (k = 0; k < 2; k++) {
        uint32_t f = alg_formant(alg_lv(in->p[0]), k, sh), q = (f / ((in->inc >> 8) | 1u));   /* formant / note, Q8 */
        h[k] = q >> 8;
        fr[k] = (int32_t)(q & 255u) * 16;
    }
    /* x = w sin : plus le formant est large, plus l'impulsion est étroite. w ~ 3 x largeur / note (Q12), borné par la table */
    w = clamp((int32_t)((uint32_t)(bw * 36523) / ((in->inc >> 15) | 1u)), 600, 32 * 4096 - 1);
    for (i = 0; i < n; i++) {
        int32_t sn = sine_i(s->ph >> 1), g = alg_lor((int32_t)((uint32_t)(sn >> 1) * (uint32_t)(w >> 3) >> 11)), y;
        int32_t c1 = alg_mix(alg_cos(s->ph * h[0]), alg_cos(s->ph * (h[0] + 1u)), fr[0]);
        int32_t c2 = alg_mix(alg_cos(s->ph * h[1]), alg_cos(s->ph * (h[1] + 1u)), fr[1]);
        y = (g * ((c1 * 5 + c2 * 3) >> 3)) >> 15;
        o[i] = alg_dc(&s->dc, y);
        s->ph += in->inc;
    }
}

/* ---- le vocodeur */
#define ALG_NBAND 8
static int32_t alg_cross_view[ALG_NBAND];
typedef struct { int32_t seed, env[ALG_NBAND], m[ALG_NBAND][2], c[ALG_NBAND][2], lp, crk; uint32_t p1, p2; alg_paf_t voix; } alg_cross_t;
static void alg_cross(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_cross_t *s = st;
    alg_in_t vi = {in->inc, {in->p[0], 45 << 8, 64 << 8}, in->vel, in->gate};
    int32_t v[CTL], q = 3400 - alg_lv(in->p[1]) * 3 / 4, mt = alg_lv(in->p[2]), wv, wm, wf;
    uint32_t i, k, i2 = alg_mul12(in->inc, 11289u);
    tsvf_t c[ALG_NBAND];
    alg_paf(&s->voix, &vi, v, n);
    for (k = 0; k < ALG_NBAND; k++)                     /* 230 Hz .. 5,2 kHz, espacées de ~0,65 octave */
        tsvf_coef_k(&c[k], (int32_t)(41u + k * 9u) << 8, q);
    wv = mt < 2048 ? 4096 - 2 * mt : 0;                 /* fondu vent -> métal -> feu */
    wf = mt > 2048 ? 2 * mt - 4096 : 0;
    wm = 4096 - wv - wf;
    for (i = 0; i < n; i++) {
        int32_t nz = alg_n16(&s->seed), x, y = 0;
        s->lp += (nz - s->lp) >> 2;                     /* vent : bruit adouci */
        if (alg_u12(&s->seed) < 14)                     /* feu : des craquements */
            s->crk = 32767;
        s->crk -= s->crk >> 5;
        x = (s->lp * (wv >> 2) >> 9) + (sine_i(s->p1 + (uint32_t)mul_wrap(sine_i(s->p2), 210000)) * (wm >> 2) >> 10) +
            ((nz * (s->crk >> 5) >> 10) * (wf >> 2) >> 9);
        x = clamp(x, -60000, 60000);
        s->p1 += in->inc * 3u;
        s->p2 += i2;
        for (k = 0; k < ALG_NBAND; k++) {
            int32_t e = alg_bp(&c[k], v[i] >> 1, s->m[k]);
            e = e < 0 ? -e : e;
            s->env[k] += (e - s->env[k]) >> (e > s->env[k] ? 6 : 9);                        /* monte en ~1,5 ms, descend en ~12 ms */
            y += (alg_bp(&c[k], x >> 1, s->c[k]) >> 3) * (clamp(s->env[k], 0, 32767) >> 3) >> 8;
        }
        o[i] = softclip(clamp(y * 3, -65000, 65000));
    }
    for (k = 0; k < ALG_NBAND; k++)
        alg_cross_view[k] = s->env[k];
}
