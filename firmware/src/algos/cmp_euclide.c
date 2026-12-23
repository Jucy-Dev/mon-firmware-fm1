/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * EUCLIDE — composition RYTHME
 * ============================================================================================
 * Idée       Trois rythmes de longueurs différentes glissent l'un sur l'autre.
 * Calcul     k coups répartis le plus régulièrement possible sur n pas ; forme directe : un coup au pas i si (i x
 *            k) mod n < k. Les trois cercles se réalignent au plus petit multiple commun : 22 s, 1 min 48, 4 min
 *            05 ou 5 min 34 à 140 BPM.
 * Année      2004
 * Auteur     Godfried Toussaint, d'après Euclide (vers 300 av. J.-C.).
 * Source 1   G. Toussaint, « The Euclidean Algorithm Generates Traditional Musical Rhythms », 2005 (PDF) :
 *            https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf
 * Source 2   Euclidean rhythm : https://en.wikipedia.org/wiki/Euclidean_rhythm
 * Potard A   LONGUEUR : 13-8-16, 7-9-16, 13-11-16, 13-15-16
 * Potard B   DENSITE : nombre de coups, -2 à +2
 * Potard C   DECALAGE du 2e et du 3e cercle
 * Sur FM-1   36 octets, trois tests par pas. 1er cercle : kick ; 2e : caisse ; 3e : le timbre en cours. */

static struct { int32_t n, k, i; } cmp_eu[3];         /* pour l'écran : longueur, coups, position */
static const uint8_t CMP_EU[4][3] = {{13, 8, 16}, {7, 9, 16}, {13, 11, 16}, {13, 15, 16}};
static void cmp_euclide(void)
{
    static const uint8_t base[3] = {5, 3, 7};
    int32_t t;
    for (t = 0; t < 3; t++) {
        int32_t n = CMP_EU[cmp_p[0] / 32][t], k = clamp(base[t] + (cmp_p[1] - 64) / 32 + (cmp_p[1] == 127), 1, n - 1);
        int32_t i = (cmp_step + t * cmp_p[2] * n / 256) % n;
        cmp_eu[t].n = n;
        cmp_eu[t].k = k;
        cmp_eu[t].i = i;
        if (i * k % n >= k)
            continue;
        if (t == 0)
            cmp_drum(CMP_KICK, i ? 97 : 127, 128);
        else if (t == 1)
            cmp_drum(CMP_SNARE, i ? 112 : 127, 100);
        else
            cmp_play(72, i ? 95 : 110, 1, cmp_step & 1 ? 215 : 40);
    }
}
