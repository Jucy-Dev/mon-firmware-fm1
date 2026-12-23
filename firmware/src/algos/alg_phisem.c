/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * PHISEM — timbre METAL
 * ============================================================================================
 * Idée       Des grains qui s'entrechoquent dans une coque : maracas, gravier, gouttes de verre.
 * Calcul     On ne simule pas les grains, on tire au sort les chocs : énergie qui s'épuise, probabilité de choc,
 *            petit bruit très court, deux résonances (SVF de Simper).
 * Année      1997
 * Auteur     Perry Cook (Princeton).
 * Source 1   P. Cook, Shakers et PhISEM, Princeton :
 *            https://soundlab.cs.princeton.edu/research/controllers/shakers/
 * Source 2   G. Scavone, McGill, PhISEM : https://caml.music.mcgill.ca/~gary/618/week12/node12.html
 * Potard A   densité des chocs
 * Potard B   hauteur de la coque
 * Potard C   résonance de la coque
 * Sur FM-1   ~77 instructions par échantillon, 32 octets par voix. Une secousse par croche à 140 BPM, pas encore
 *            calée sur le tempo. */

typedef struct { int32_t seed, e, snd, ic[2], ic2[2]; uint32_t sh; } alg_phisem_t;
static void alg_phisem(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_phisem_t *s = st;
    int32_t a = alg_lv(in->p[0]), q = alg_lv(in->p[2]), prob = 2 + ((a * a) >> 14), k = 2600 - ((q * 2560) >> 12), cut, g;
    uint32_t i;
    tsvf_t c1, c2;
    cut = in->p[1] / 2 + 14000 + (int32_t)(in->inc >> 17);                                  /* suit un peu la note */
    tsvf_coef_k(&c1, cut, k);
    tsvf_coef_k(&c2, cut + 2300, k);
    g = 9 + (q >> 9);
    s->sh += 0x00DE0000u;                               /* le poignet : une secousse par croche à 140 BPM */
    if (in->gate && s->sh < 0x00DE0000u)
        s->e = 32767;
    s->e -= s->e >> 7;                                  /* l'énergie s'épuise */
    for (i = 0; i < n; i++) {
        int32_t y;
        if (alg_u12(&s->seed) < prob)                   /* un choc : plus il reste d'énergie, plus il est fort */
            s->snd += (s->e * (1024 + (alg_u12(&s->seed) >> 1))) >> 12;
        s->snd -= s->snd >> 4;                          /* un choc dure ~0,4 ms (0,95 par échantillon chez Cook) */
        s->snd = s->snd > 32767 ? 32767 : s->snd;
        y = (alg_n16(&s->seed) * (s->snd >> 2)) >> 15;
        y = alg_bp(&c1, y, s->ic) + alg_bp(&c2, y, s->ic2);
        o[i] = alg_sat((y * g) >> 4);
    }
}
static void alg_phisem_on(void *st) { ((alg_phisem_t *)st)->e = 32767; }
