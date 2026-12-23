/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * ADDITIF — timbre BRILLANT
 * ============================================================================================
 * Idée       16 sinus empilés dont les partiels s'écartent : orgue, puis cloche, puis gong.
 * Calcul     Partiel n à n f0 (1 + B n^2), approximation de la dérive des cordes raides n sqrt(1 + 2 B n^2).
 *            Chaque partiel a son extinction, plus rapide en montant ; muet au-delà de ~19 kHz.
 * Année      années 1960, loi de 1964
 * Auteur     Jean-Claude Risset et Max Mathews (la synthèse) ; Harvey Fletcher (la dérive des partiels).
 * Source 1   H. Fletcher, « Normal Vibration Frequencies of a Stiff Piano String », JASA 36, 1964 :
 *            https://physics.byu.edu/docs/publication/1501
 * Source 2   Inharmonicity : https://en.wikipedia.org/wiki/Inharmonicity
 * Source 3   J. O. Smith, Spectral Audio Signal Processing : https://ccrma.stanford.edu/~jos/sasp/
 * Potard A   dérive B, 0 à 1/256 (le 16e partiel arrive à x 2)
 * Potard B   brillance : pente entre deux partiels
 * Potard C   extinction : 0 = bourdon sans fin
 * Sur FM-1   ~414 instructions par échantillon, 132 octets par voix : ~4 voix. Le plus cher des timbres tenus
 *            avec CROISEE. */

#define ALG_NADD 16
typedef struct { int32_t e[ALG_NADD]; uint32_t ph[ALG_NADD]; uint8_t on; } alg_addi_t;
static void alg_addi(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_addi_t *s = st;
    int32_t dr = alg_lv(in->p[0]), br = 1200 + alg_lv(in->p[1]) * 11 / 16, die = alg_lv(in->p[2]), w = 4096, sum = 0, a0[ALG_NADD], a1[ALG_NADD];
    uint32_t i, j, inc[ALG_NADD], b = in->inc > 0x3FFFFFFFu ? 0x3FFFFFFFu : in->inc;
    dr = (dr * dr) >> 12;
    for (j = 0; j < ALG_NADD; j++) {
        uint32_t k = j + 1u, r = 4096u * k + (((uint32_t)dr * k * k * k) >> 8);
        if (!s->on)
            s->e[j] = 1 << 24;
        a0[j] = s->e[j] >> 12;
        s->e[j] -= ((s->e[j] >> 10) * ((die * (int32_t)(k + 2u)) >> 8)) >> 7;               /* plus vite en montant */
        a1[j] = s->e[j] >> 12;
        inc[j] = alg_mul12(b, r);
        if ((b >> 16) * (r >> 4) > 0x7000000u)          /* au-delà de ~19 kHz : muet */
            inc[j] = 0, a0[j] = a1[j] = 0;
        sum += w;
        a0[j] = (a0[j] * w) >> 12;
        a1[j] = (a1[j] * w) >> 12;
        w = (w * br) >> 12;                             /* pente : chaque partiel est x 0,29 .. x 0,98 du précédent */
    }
    s->on = 1;
    sum = (3 << 24) / (sum + 4096);                     /* niveau : ~3 fois la moyenne, la saturation retient les crêtes */
    for (i = 0; i < n; i++) {
        int32_t y = 0;
        for (j = 0; j < ALG_NADD; j++) {
            y += (sine_i(s->ph[j]) * (a0[j] + (((a1[j] - a0[j]) * (int32_t)i) >> CTL_LOG2))) >> 15;
            s->ph[j] += inc[j];
        }
        o[i] = softclip(clamp((y * (sum >> 2)) >> 8, -65000, 65000));                       /* y Q12 (<= 65536) */
    }
}
