/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* FM2 : synthèse FM à 2 opérateurs (un modulateur sinus -> une porteuse sinus).
 *
 * Source : J. M. Chowning, « The Synthesis of Complex Audio Spectra by Means of Frequency
 * Modulation », JAES 21 (1973) ; formulation en modulation de phase comme dans
 * J. O. Smith III, Spectral Audio Signal Processing, « FM Synthesis »
 * (https://ccrma.stanford.edu/~jos/sasp/), qui est ce que font les synthés « FM » numériques :
 *
 *     mod(t) = sin(2 pi fm t + fb * mod(t - 1))
 *     out(t) = sin(2 pi fc t + I(t) * mod(t))
 *
 *   fc = note x CARR, fm = note x RATIO (+ FINE)
 *   I(t) = indice de modulation : 0 = sinus pur ; plus il monte, plus il y a d'harmoniques
 *          (raies à fc +- k fm, d'amplitudes données par les fonctions de Bessel J_k(I)).
 *   L'indice suit une petite enveloppe AD : il part de INDEX à chaque note, puis descend
 *   vers INDEX x SUST en DECAY (son brillant à l'attaque qui s'adoucit : cloche, piano électrique).
 *   fb (FDBK) : le modulateur se module lui-même (« feedback » à la DX7) -> spectre en dent de scie.
 *
 * Calcul (règles du FM-1, voir CLAUDE.md et bsp/docs/CPU.md) :
 *   - entiers uniquement ; phases en uint32_t (un tour d'onde = 2^32, le débordement = un tour) ;
 *   - AUCUNE multiplication 64 bits (elles font planter le pi32v2 au milieu de lectures 16 bits) ;
 *   - par échantillon : 2 lectures de sinus (table SINE de dsp.c) et quelques multiplications 32 bits ;
 *     tout le reste (rapports, indice, enveloppe) est calculé une fois par bloc de CTL = 32 échantillons.
 *
 * Unités de l'indice : sine_i() rend un Q15 (+-32767 = +-1). Un décalage de phase de I radians vaut
 * I / (2 pi) x 2^32 ; pour un mod en Q15 on multiplie donc par K = I / (2 pi) x 2^17 = I x 20861.
 *   INDEX 0..127 -> K = INDEX^2 x 10 (courbe douce sous le potard), max 161290 soit I ~ 7,7 rad.
 *   FDBK  0..127 -> Kfb = FDBK^2 x 2, max 32258 soit ~ 1,5 rad (au-delà le feedback devient du bruit).
 *
 * État d'une voix : ph[0] phase porteuse, ph[1] phase modulateur,
 *   s[0] enveloppe de l'indice (Q24, 1 << 24 = 1), s[1] s[4] deux dernières sorties du modulateur
 *   (le feedback utilise leur moyenne : stabilise la boucle, comme la DX7), s[5] K du bloc précédent
 *   (on glisse de l'ancien K au nouveau sur le bloc : pas de « marches » audibles quand on tourne INDEX). */

/* rapports de fréquence en Q12 (4096 = 1) : RATIO (modulateur) et CARR (porteuse) */
static const char *const N_FM2_RATIO[] = {"0.5", "1", "1.5", "2", "2.5", "3", "3.5", "4",
                                          "5", "6", "7", "8", "9", "11", "13", "1.41"};
static const uint16_t FM2_RATIO_Q12[] = {2048, 4096, 6144, 8192, 10240, 12288, 14336, 16384,
                                         20480, 24576, 28672, 32768, 36864, 45056, 53248, 5793};   /* 1.41 = racine de 2 : cloches inharmoniques */
static const char *const N_FM2_CARR[] = {"0.5", "1", "2", "3", "4"};
static const uint16_t FM2_CARR_Q12[] = {2048, 4096, 8192, 12288, 16384};

/* inc x r / 4096 en 32 bits (r < 2^16) : partie haute et partie basse séparées, sans produit 64 bits.
 * Au-delà de la fréquence d'échantillonnage le résultat déborde, mais une telle fréquence n'a de toute
 * façon plus de sens (repliement) ; le débordement d'un uint32_t est défini en C. */
static inline uint32_t fm2_scale_inc(uint32_t inc, uint32_t r)
{
    return (inc >> 12) * r + (((inc & 4095u) * r) >> 12);
}

static void fm2_note_on(track_t *t, voice_t *v)
{
    (void)t;
    v->s[0] = 1 << 24;                                  /* l'indice repart de INDEX : attaque brillante */
    v->s[1] = v->s[4] = 0;                              /* mémoire du feedback */
    v->s[5] = 0;
    if (!v->env && !v->env_out)                         /* voix neuve (pas un redéclenchement) : phases à 0 = */
        v->ph[0] = v->ph[1] = 0;                        /* sinus à 0, donc pas de clic au départ */
}

static void fm2_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t cinc, minc, cph = v->ph[0], mph = v->ph[1], i;
    int32_t env = v->s[0], m1 = v->s[1], m2 = v->s[4], k0 = v->s[5];
    int32_t idx, k1, kfb, vf, fine;

    /* --- une fois par bloc --- */
    /* fréquences : m->inc est l'incrément de phase de la note (hauteur, bend, glide déjà appliqués) */
    cinc = fm2_scale_inc(m->inc, FM2_CARR_Q12[clamp(p[P_E5], 0, (int32_t)NELEM(FM2_CARR_Q12) - 1)]);
    minc = fm2_scale_inc(m->inc, FM2_RATIO_Q12[clamp(p[P_E0], 0, (int32_t)NELEM(FM2_RATIO_Q12) - 1)]);
    fine = clamp(p[P_E6], -64, 63);                     /* FINE : +-64 / 4096 = +-1,6 % (~ +-27 cents) : battements */
    minc += (uint32_t)((int32_t)(minc >> 12) * fine);

    /* enveloppe de l'indice : env -> SUST par pas de 1 / T par bloc (exponentielle, T en blocs de 0,73 ms).
     * DECAY 127 = pas de descente. T = 2 + DECAY^2 / 4 : de ~1,5 ms à ~2,9 s. Une division par bloc et par voix. */
    if (p[P_E2] < 127) {
        int32_t target = clamp(p[P_E3], 0, 127) * 132104;   /* SUST 0..127 -> Q24 (127 x 132104 ~ 1 << 24) */
        int32_t T = 2 + (p[P_E2] * p[P_E2]) / 4;
        env += (target - env) / T;
    }

    /* indice : INDEX + modulation SHAPE de l'hôte (LFO, matrice ; 64 << 8 = neutre) */
    idx = clamp(p[P_E1] + ((m->shape - (64 << 8)) >> 8), 0, 127);
    k1 = idx * idx * 10;                                /* <= 161290 (< 2^18) */
    k1 = (k1 * (env >> 12)) >> 12;                      /* x env (Q12) : <= 161290 x 4096 < 2^30 */
    /* VEL : quelle part de l'indice dépend de la vélocité (0 = aucune, 127 = toute) */
    vf = 127 * 127 - clamp(p[P_E7], 0, 127) * (127 - (int32_t)v->vel);   /* 0..16129 ~ Q14 */
    k1 = (k1 * (vf >> 2)) >> 12;                        /* x vf : <= 161290 x 4032 < 2^30 */
    kfb = p[P_E4] * p[P_E4] * 2;

    /* --- par échantillon --- */
    for (i = 0; i < n; i++) {
        int32_t k = k0 + (((k1 - k0) * (int32_t)i) >> CTL_LOG2);   /* K glisse de k0 à k1 sur le bloc */
        int32_t mod = sine_i(mph + (uint32_t)mul_wrap((m1 + m2) >> 1, kfb));
        int32_t car = sine_i(cph + (uint32_t)mul_wrap(mod, k));   /* modulation de phase, enroulée sur un tour */
        m2 = m1;
        m1 = mod;
        mph += minc;
        cph += cinc;
        out[i] += voice_amp(car, m, i);                 /* sinus Q15 pleine échelle -> niveau d'une voix (VOICE_FS) */
    }

    v->ph[0] = cph;
    v->ph[1] = mph;
    v->s[0] = env;
    v->s[1] = m1;
    v->s[4] = m2;
    v->s[5] = k1;
}

static const preset_t FM2_PRESETS[] = {
    /* RATIO INDEX DECAY SUST | FDBK CARR FINE VEL */
    {"E.PIANO", {1, 62, 72, 12, 0, 1, 3, 90}, {0, 85, 50, 55}, 0, 0, FX(0, 40, 10, 35), PAT(3)},
    {"BELL", {6, 78, 104, 0, 0, 1, 0, 60}, {0, 110, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},
    {"FM BASS", {1, 72, 48, 28, 45, 1, 0, 50}, {0, 70, 70, 30}, 0, 1, FX(10, 0, 0, 5), PAT(2)},
    {"METAL", {15, 92, 127, 127, 20, 1, 0, 30}, {20, 90, 100, 80}, 0, 0, FX(0, 30, 30, 60), PAT(5)},
};

static const engine_t ENG_FM2 = {
    .name = "FM2",
    .page_title = {"FM", "TONE"},
    .edit = {
        {"RATIO", F_ENUM, 0, 15, 1, N_FM2_RATIO, 0},
        {"INDEX", F_INT, 0, 127, 40, 0, 0},
        {"DECAY", F_INT, 0, 127, 127, 0, 0},
        {"SUST", F_PCT, 0, 127, 127, 0, 0},
        {"FDBK", F_PCT, 0, 127, 0, 0, 0},
        {"CARR", F_ENUM, 0, 4, 1, N_FM2_CARR, 0},
        {"FINE", F_INT, -64, 63, 0, 0, 0},
        {"VEL", F_PCT, 0, 127, 64, 0, 0},
    },
    .presets = FM2_PRESETS,
    .npresets = NELEM(FM2_PRESETS),
    .note_on = fm2_note_on,
    .render = fm2_render,
    .knob = {P_E0, P_E1, P_E2, P_E4},
};
