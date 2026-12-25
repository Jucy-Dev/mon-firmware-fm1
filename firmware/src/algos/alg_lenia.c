/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * LENIA — timbre NAPPE
 * ============================================================================================
 * Idée       Un jeu de la vie sans tout ou rien : des créatures floues règlent 8 harmoniques.
 * Calcul     Chaque case regarde un anneau de voisins (rayon 4) ; une cloche de croissance (centre mu, largeur
 *            0,11 mu) la fait grandir ou s'effacer. 8 capteurs de 4 x 4 cases donnent le volume de 8 partiels.
 *            Largeur choisie par balayage : la grille y reste vivante.
 * Année      2018
 * Auteur     Bert Wang-Chak Chan.
 * Source 1   B. W.-C. Chan, « Lenia, Biology of Artificial Life » (PDF) : https://arxiv.org/pdf/1812.05433
 * Source 2   Lenia : https://en.wikipedia.org/wiki/Lenia
 * Potard A   espèce : mu, 0,17 à 0,26
 * Potard B   vitesse d'évolution
 * Potard C   étire les partiels : inharmonique
 * Sur FM-1   ~227 instructions par échantillon et par voix, 68 octets, plus la grille 24 x 24 commune à la piste
 *            (2,4 Kio) calculée une ligne par bloc : ~6 voix. */

#define ALG_LN 24
static struct { int16_t g[2][ALG_LN * ALG_LN]; int32_t seed, row, wait, amp[8]; uint8_t cur; } alg_len SFX_POOL;
static void alg_len_seed(void)
{
    uint32_t i;
    for (i = 0; i < ALG_LN * ALG_LN; i++)
        alg_len.g[alg_len.cur][i] = (int16_t)(noise32(&alg_len.seed) >> 24 < 115 ? alg_u12(&alg_len.seed) : 0);
}
static void alg_len_tick(const int32_t *p)
{
    int32_t mu = 696 + alg_lv(p[0]) * 90 / 1000, rec = (1 << 20) / (mu * 11 / 100), slow = (127 - (p[1] >> 8)) / 12, j, y = alg_len.row;
    const int16_t *a = alg_len.g[alg_len.cur];
    int16_t *b = alg_len.g[alg_len.cur ^ 1u] + y * ALG_LN;
    uint32_t k, s;
    if (!alg_len.seed) {                                /* premier passage */
        alg_len.seed = 0x1E41A;
        alg_len_seed();
    }
    if (++alg_len.wait <= slow)
        return;
    alg_len.wait = 0;
    for (j = 0; j < ALG_LN; j++) {
        int32_t u = 0, d, e;
        for (k = 0; k < NELEM(ALG_RING); k++) {
            int32_t yy = y + ALG_RING[k][1], xx = j + ALG_RING[k][0];
            yy += yy < 0 ? ALG_LN : yy >= ALG_LN ? -ALG_LN : 0;
            xx += xx < 0 ? ALG_LN : xx >= ALG_LN ? -ALG_LN : 0;
            u += ALG_RING[k][2] * a[yy * ALG_LN + xx];
        }
        d = (u >> 12) - mu;
        d = ((d < 0 ? -d : d) * rec) >> 12;             /* |u - mu| / sigma, Q8 */
        e = d > 1023 ? 0 : alg_exp((d * d) >> 5);       /* exp(-d^2 / 2) */
        b[j] = (int16_t)clamp(a[y * ALG_LN + j] + (2 * e - 32767) / 56, 0, 4096);           /* pas de temps 1/7 */
    }
    if (++alg_len.row < ALG_LN)
        return;
    alg_len.row = 0;
    alg_len.cur ^= 1u;
    a = alg_len.g[alg_len.cur];
    for (s = 0, y = 0, k = 0; k < ALG_LN * ALG_LN; k++) {
        y += a[k];
        s += a[k] > 2048;
    }
    if (y < 40000 || s > 500)                           /* presque vide, ou pleine : on ressème */
        alg_len_seed();
    for (k = 0; k < 8; k++) {
        int32_t v = 0, r;
        for (r = 0; r < 4; r++)
            for (j = 0; j < 4; j++)
                v += a[((int32_t)(k & 3u) * 6 + 1 + r) * ALG_LN + (int32_t)(k >> 2) * 12 + 4 + j];
        alg_len.amp[k] = v >> 4;                        /* 0 .. 4096 */
    }
}
typedef struct { int32_t am[8], dc; uint32_t ph[8]; } alg_lenia_t;
static void alg_lenia(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    static const uint16_t part[8] = {4096, 8192, 6144, 12288, 16384, 20480, 28672, 36864};  /* 1 2 1,5 3 4 5 7 9 */
    static const uint8_t vol[8] = {64, 50, 46, 36, 30, 26, 20, 16};
    alg_lenia_t *s = st;
    int32_t a0[8], spr = alg_lv(in->p[2]);
    uint32_t i, j, inc[8];
    for (j = 0; j < 8; j++) {
        uint32_t r = part[j] + (((uint32_t)spr * j * j) >> 4);
        a0[j] = s->am[j];
        s->am[j] += (alg_len.amp[j] * vol[j] / 32 - s->am[j]) / 24;                          /* ~17 ms : fondu */
        inc[j] = alg_mul12(in->inc > 0x07FFFFFFu ? 0x07FFFFFFu : in->inc, r > 65535u ? 65535u : r);
        if (inc[j] > 0x70000000u)
            inc[j] = s->am[j] = 0;
    }
    for (i = 0; i < n; i++) {
        int32_t y = 0;
        for (j = 0; j < 8; j++) {
            y += (sine_i(s->ph[j]) * ((a0[j] + (((s->am[j] - a0[j]) * (int32_t)i) >> CTL_LOG2)) >> 1)) >> 12;
            s->ph[j] += inc[j];
        }
        o[i] = softclip(clamp(y, -65000, 65000));
    }
}
