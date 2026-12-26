/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * HEXA — timbre METAL
 * ============================================================================================
 * Idée       La tôle de la TR-808 : six ondes carrées désaccordées qui grésillent ensemble, comme une cymbale.
 * Calcul     Six carrés aux rapports du circuit (205,3 304,4 369,6 522,7 540 800 Hz), ici transposés par la note,
 *            puis ses deux passe-bande (3 440 et 7 100 Hz). Bords étalés sur un échantillon. FER multiplie les
 *            carrés deux à deux : maison.
 * Année      1980
 * Auteur     Roland, pour la TR-808 ; étude du circuit : Kurt Werner, Jonathan Abel, Julius O. Smith (2014).
 * Source 1   K. Werner, J. Abel, J. O. Smith, « The TR-808 Cymbal », ICMC-SMC, 2014 (PDF) :
 *            https://speech.di.uoa.gr/ICMC-SMC-2014/images/VOL_2/1453.pdf
 * Source 2   G. Reid, « Practical Cymbal Synthesis », Sound On Sound, 2002 :
 *            https://www.soundonsound.com/techniques/practical-cymbal-synthesis
 * Potard A   écart entre les six ondes : 0 = unisson, 64 = la vraie 808
 * Potard B   couleur : brut, puis bande basse, puis bande haute
 * Potard C   fer : de la somme au produit
 * Sur FM-1   ~208 instructions par échantillon (estimation faite sur le Mac), 48 octets par voix. */

typedef struct { uint32_t ph[6]; int32_t lo[2], hi[2], dc; uint8_t on; } alg_hexa_t;
static const uint16_t ALG_HX[6] = {4096, 6073, 7374, 10428, 10774, 15961};                  /* rapports à 205,3 Hz, Q12 */
#define ALG_HZ(f) ((uint32_t)((double)(f) / FS * 4294967296.0))                             /* constante, à la compilation */
static void alg_hexa(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_hexa_t *s = st;
    int32_t e = alg_lv(in->p[0]), q = alg_lv(in->p[1]), fe = alg_lv(in->p[2]), sl[6];
    uint32_t i, j, inc[6], b = in->inc > 0x0FFFFFFFu ? 0x0FFFFFFFu : in->inc;
    tsvf_t c1, c2;
    alg_bp_at(&c1, ALG_HZ(3440), 1400);
    alg_bp_at(&c2, ALG_HZ(7100), 1400);
    for (j = 0; j < 6u; j++) {
        uint32_t v = alg_mul12(b, 4096u + (uint32_t)(((ALG_HX[j] - 4096) * e) >> 11));
        inc[j] = v > 0x60000000u ? 0x60000000u : v;
        sl[j] = (int32_t)(10800u * 256u / ((inc[j] >> 15) | 1u));                           /* pente : +-5400 en un échantillon */
        sl[j] = sl[j] > 60000 ? 60000 : sl[j];
        if (!s->on)
            s->ph[j] = j * 0x2AAAAAABu;                 /* départs étalés : pas de pic au début */
    }
    s->on = 1;
    for (i = 0; i < n; i++) {
        int32_t k[6], y, z, l, h;
        for (j = 0; j < 6u; j++) {
            k[j] = clamp((osc_tri(s->ph[j]) * sl[j]) >> 8, -5400, 5400);
            s->ph[j] += inc[j];
        }
        y = k[0] + k[1] + k[2] + k[3] + k[4] + k[5];
        z = (k[0] * k[1] + k[2] * k[3] + k[4] * k[5]) >> 11;                                /* +-42700 */
        y = alg_dc(&s->dc, alg_mix(y, z, fe));
        l = alg_bp(&c1, y, s->lo);                      /* gain 3 au centre : les aigus des carrés sont faibles */
        h = alg_bp(&c2, y, s->hi) * 2;
        o[i] = softclip(clamp(q < 2048 ? alg_mix(y, l, q * 2) : alg_mix(l, h, q * 2 - 4096), -65535, 65535));
    }
}
