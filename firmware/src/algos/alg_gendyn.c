/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * GENDYN — timbre CHAOTIQUE
 * ============================================================================================
 * Idée       L'onde se redessine au hasard à chaque tour : une note qui respire, ou un insecte électrique.
 * Calcul     Une période = 3 à 15 points reliés par des droites. À chaque passage, l'amplitude et la durée d'un
 *            point font un pas au hasard et rebondissent sur deux barrières. Ici les durées restent autour de la
 *            note jouée.
 * Année      1991
 * Auteur     Iannis Xenakis.
 * Source 1   Gendy3, IRCAM : https://brahms.ircam.fr/en/work/gendy3
 * Source 2   N. Collins, code de Gendy pour SuperCollider :
 *            https://sources.debian.org/src/supercollider/1%3A3.13.0%2Brepack-3/server/plugins/GendynUGens.cpp
 * Source 3   I. Xenakis, Formalized Music, Pendragon, 1992
 * Potard A   pas de l'amplitude
 * Potard B   dérive : liberté des durées, donc de la justesse
 * Potard C   nombre de points, 3 à 15
 * Sur FM-1   ~37 instructions par échantillon, 84 octets par voix. */

typedef struct { uint32_t ph; int32_t seed, a, b; uint8_t i; int16_t amp[16], dur[16]; } alg_gendyn_t;
static inline int32_t alg_mirror(int32_t x, int32_t m) { return x > m ? 2 * m - x : x < -m ? -2 * m - x : x; }
static void alg_gendyn(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_gendyn_t *s = st;
    int32_t sa = alg_lv(in->p[0]), sd = alg_lv(in->p[1]);
    uint32_t np = 3u + (uint32_t)(in->p[2] >> 8) / 10u, base = (in->inc > 0x07FFFFFFu ? 0x07FFFFFFu : in->inc) * np, i;
    uint32_t sp = alg_mul12(base, (uint32_t)(4096 + ((s->dur[s->i & 15] * sd) >> 15)));
    sa = (sa * sa) >> 12;                               /* pas au carré : fin en bas du potard */
    for (i = 0; i < n; i++) {
        o[i] = s->a + (((s->b - s->a) * (int32_t)(s->ph >> 17)) >> 15);
        s->ph += sp;
        if (s->ph < sp) {                               /* point suivant */
            uint32_t k = s->i = (uint8_t)((s->i + 1u) % np);
            s->amp[k] = (int16_t)alg_mirror(s->amp[k] + ((alg_n16(&s->seed) * sa) >> 13), 30000);
            s->dur[k] = (int16_t)alg_mirror(s->dur[k] + ((alg_n16(&s->seed) * sd) >> 14), 30000);
            s->a = s->b;
            s->b = s->amp[k];
            sp = alg_mul12(base, (uint32_t)(4096 + ((s->dur[k] * sd) >> 15)));
        }
    }
}
static void alg_gendyn_on(void *st)
{
    alg_gendyn_t *s = st;
    uint32_t k;
    for (k = 0; k < 16; k++)                            /* départ : une onde simple, que le hasard va déformer */
        s->amp[k] = (int16_t)((k & 1 ? -20000 : 20000) + alg_n16(&s->seed) / 4);
}
