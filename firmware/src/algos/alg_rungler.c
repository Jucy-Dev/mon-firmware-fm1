/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * RUNGLER — timbre CHAOTIQUE
 * ============================================================================================
 * Idée       Deux oscillateurs se bousculent à travers 8 bits de mémoire : des motifs de bips qui se répètent
 *            presque.
 * Calcul     L'oscillateur 2 fait avancer un registre ; le bit qui entre = signe de l'oscillateur 1 XOR bit qui
 *            sort. Les 3 derniers bits font une tension à 8 niveaux qui pousse la hauteur des deux.
 * Année      années 2000, décrit en 2009
 * Auteur     Rob Hordijk (Benjolin, Blippoo Box).
 * Source 1   Rob Hordijk Rungler, sdiy.info : https://sdiy.info/wiki/Rob_Hordijk_Rungler
 * Source 2   Rob Hordijk, Synth Anatomy :
 *            https://synthanatomy.com/2022/09/rip-rob-hordijk-dutch-synth-designer-dies-at-64.html
 * Source 3   R. Hordijk, « The Blippoo Box », Leonardo Music Journal 19, 2009
 * Potard A   horloge : l'oscillateur 2, de note / 40 à note x 4
 * Potard B   chaos : force de la tension sur les hauteurs
 * Potard C   sortie : du triangle à la comparaison des deux oscillateurs
 * Sur FM-1   ~38 instructions par échantillon, 16 octets par voix. */

typedef struct { uint32_t p1, p2; int32_t dc; uint8_t reg; } alg_rung_t;
static void alg_rungler(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_rung_t *s = st;
    uint32_t i, i2 = alg_mul12(in->inc, alg_ratio((in->p[0] >> 8) * 11 - 1024));   /* note / 40 .. note x 4 */
    int32_t dep = alg_lv(in->p[1]), c = alg_lv(in->p[2]);
    uint32_t e1, e2, f;
    f = 4096u + (uint32_t)(dep * (s->reg & 7));         /* x 1 .. x 8 */
    e1 = alg_mul12(in->inc > 0x0FFFFFFFu ? 0x0FFFFFFFu : in->inc, f);
    e2 = alg_mul12(i2 > 0x0FFFFFFFu ? 0x0FFFFFFFu : i2, 4096u + (f - 4096u) / 4u);
    for (i = 0; i < n; i++) {
        int32_t t1 = osc_tri(s->p1), t2 = osc_tri(s->p2);
        o[i] = alg_dc(&s->dc, alg_mix(t1, t1 > t2 ? 26000 : -26000, c));
        s->p1 += e1;
        s->p2 += e2;
        if (s->p2 < e2) {                               /* coup d'horloge : le registre avance d'un cran */
            s->reg = (uint8_t)((s->reg << 1) | (((s->p1 >> 31) ^ (s->reg >> 7)) & 1u));
            f = 4096u + (uint32_t)(dep * (s->reg & 7));
            e1 = alg_mul12(in->inc > 0x0FFFFFFFu ? 0x0FFFFFFFu : in->inc, f);
            e2 = alg_mul12(i2 > 0x0FFFFFFFu ? 0x0FFFFFFFu : i2, 4096u + (f - 4096u) / 4u);
        }
    }
}
