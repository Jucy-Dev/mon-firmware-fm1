/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * SYRINX — timbre VOIX
 * ============================================================================================
 * Idée       La gorge d'un oiseau : deux gestes, souffler et tendre, suffisent à faire un chant.
 * Calcul     x' = y ; y' = -k x + (p - b) y - c x^2 y : une lèvre élastique (k, la tension) entretenue par l'air
 *            (p, la pression). Sous le seuil, silence ; au-dessus, elle vibre. Pression et tension suivent deux
 *            sinus décalés : leur décalage dessine la syllabe. Sans le conduit vocal. Pas semi-implicite :
 *            hauteur exacte. Le grain est maison.
 * Année      2011 (le modèle lu)
 * Auteur     Gabriel Mindlin et son équipe (Buenos Aires).
 * Source 1   E. Arneodo, Y. Sanz Perl, G. Mindlin, « Acoustic signatures of sound source-tract coupling », 2011 :
 *            https://pmc.ncbi.nlm.nih.gov/articles/PMC3909991
 * Source 2   E. Arneodo et al., « Prosthetic Avian Vocal Organ », PLoS Comput. Biol., 2012 :
 *            https://pmc.ncbi.nlm.nih.gov/articles/PMC3386162
 * Potard A   geste : 0 = sifflet droit, puis décalage entre souffle et tension (montant, bosse, descendant,
 *            creux)
 * Potard B   vitesse : 0 = note tenue, puis 1 à 45 syllabes par seconde
 * Potard C   rauque : raideur de la vibration, et souffle
 * Sur FM-1   ~66 instructions par échantillon (estimation faite sur le Mac), 24 octets par voix. */

typedef struct { uint32_t g; int32_t seed, x, y, w, dc; } alg_syrinx_t;
static void alg_syrinx_on(void *st)                     /* la gorge est déjà sous pression : une note courte s'entend tout de suite */
{
    ((alg_syrinx_t *)st)->g = 0xE0000000u;
    ((alg_syrinx_t *)st)->y = 4000;
}
static void alg_syrinx(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_syrinx_t *s = st;
    int32_t a = alg_lv(in->p[0]), v = alg_lv(in->p[1]), c = alg_lv(in->p[2]), pr = 8192, t = 0, w1, mu = 1000 + c * 2, w, dw, no = (c * c) >> 12;
    uint32_t i, inc;
    if (v > 64) {
        pr = alg_cos(s->g) >> 2;                        /* pression Q13 : négative = l'oiseau reprend son souffle */
        t = (alg_cos(s->g + ((uint32_t)a << 20)) >> 8) * (a < 512 ? a : 512) >> 9;          /* tension, +-127 */
        s->g += (uint32_t)(3000 + ((v * v) >> 7)) * n * 32u;                                /* 1 à 45 Hz */
    }
    inc = in->inc > 0x20000000u ? 0x20000000u : in->inc;
    inc = alg_mul12(inc, alg_ratio(t * 3 / 2));         /* la tension fait la hauteur : +-1 octave */
    inc = inc > 0x28000000u ? 0x28000000u : inc;        /* 6,9 kHz */
    w1 = sine_i(inc >> 1);                              /* 2 sin(pi f / fs), Q14 : fréquence exacte du pas semi-implicite */
    /* amortissement mu, Q12 : 0,25 (sifflet) .. 2,2 (rauque), borné dans l'aigu pour rester stable. Il ralentit la vibration (van der
     * Pol : 1 - mu^2 / 16 au 1er ordre) et le pas de calcul l'accélère (1 + w mu / 2, mesuré) : on compense les deux */
    mu = clamp((900 << 14) / (w1 | 1), 0, mu);
    w1 = clamp(w1 + (((w1 >> 3) * ((mu * mu) >> 12)) >> 13) - (((w1 >> 3) * ((w1 * mu) >> 14)) >> 10), 0, 32000);
    w = s->w ? s->w : w1;
    dw = (w1 - w) >> CTL_LOG2;
    s->w = w1;
    for (i = 0; i < n; i++) {
        int32_t z = alg_n16(&s->seed), wj = w + (((w >> 5) * ((z * no) >> 17)) >> 5), d, q;
        wj = clamp(wj, 0, 32000);
        d = clamp((((pr - ((s->x * s->x) >> 13)) >> 3) * (s->y >> 2)) >> 8, -65535, 65535); /* (p - x^2) y, Q13 */
        q = (wj * mu) >> 14;                            /* pas x amortissement, Q12 */
        s->y = clamp(s->y + ((d * (q > 1200 ? 1200 : q)) >> 12) - ((wj * s->x) >> 14) + (z >> 13), -60000, 60000);
        s->x = clamp(s->x + ((wj * s->y) >> 14), -24000, 24000);
        w += dw;
        o[i] = alg_dc(&s->dc, s->x + ((s->x * 3) >> 2));
    }
}
