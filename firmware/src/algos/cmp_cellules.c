/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * CELLULES — composition RYTHME
 * ============================================================================================
 * Idée       Une boucle de 16 pas qui se réécrit seule. Chaque cellule vivante joue quand la lecture passe.
 * Calcul     Grille de 16 pas x 8 notes en boucle. Règles : jeu de la vie (B3 / S23), HighLife (B36 / S23), et
 *            deux automates à une ligne, 90 et 30, qui descendent dans la grille. Éteinte ou figée : on ressème.
 *            3 notes par pas au plus.
 * Auteur     J. H. Conway (jeu de la vie, 1970) ; N. Thompson (HighLife, 1994) ; S. Wolfram (règles 30 et 90,
 *            1983).
 * Source 1   M. Gardner, « The fantastic combinations of John Conway's new solitaire game "life" », Scientific
 *            American 223, 1970
 * Source 2   S. Wolfram, « Statistical Mechanics of Cellular Automata », Reviews of Modern Physics 55, 1983
 * Source 3   E. R. Miranda, Cellular Automata Synthesis of Acoustic Particles :
 *            https://researchportal.plymouth.ac.uk/en/publications/cellular-automata-synthesis-of-acoustic-particles/
 * Potard A   REGLE : vie, HighLife, 90 (fractale), 30 (chaos)
 * Potard B   EVOLUTION : une génération toutes les 32 à 2 doubles croches
 * Potard C   GRAINES : densité des cellules semées
 * Sur FM-1   52 octets ; une génération = 128 cases x 8 voisins, une fois par pas au plus. */

static struct { uint16_t g[8], g1[8], g2[8]; int32_t still; } cmp_ce;     /* la grille, et ses deux états précédents */
static uint32_t cmp_rot(uint32_t x, uint32_t k) { return ((x << k) | (x >> (16u - k))) & 0xFFFFu; }
static void cmp_cell_on(void)
{
    int32_t i, j;
    for (i = 0; i < 8; i++) {
        cmp_ce.g[i] = 0;
        if (cmp_p[0] >= 64) {                             /* règles 90 et 30 : 1 à 4 graines sur la 1re ligne, la figure descend */
            for (j = 0; !i && j <= cmp_p[2] / 40; j++)
                cmp_ce.g[0] |= (uint16_t)(1u << (j ? cmp_u(16) : 0));
            continue;
        }
        for (j = 0; j < 16; j++)
            cmp_ce.g[i] |= (uint16_t)((cmp_u(127) < 8 + cmp_p[2] / 4) << j);
    }
    cmp_ce.still = 0;
}
static void cmp_life(int32_t rule)
{
    uint16_t o[8];
    int32_t i, j, live = 0, same = 1;
    memcpy(o, cmp_ce.g, sizeof o);
    if (rule >= 2) {                                    /* 90 : gauche XOR droite ; 30 : gauche XOR (centre OU droite) */
        uint32_t t = o[0], l = cmp_rot(t, 1), r = cmp_rot(t, 15);
        for (i = 7; i > 0; i--)
            cmp_ce.g[i] = o[i - 1];
        cmp_ce.g[0] = (uint16_t)(rule == 2 ? l ^ r : l ^ (t | r));
        if (!cmp_ce.g[0])
            cmp_ce.g[0] = (uint16_t)(1u << cmp_u(16));
        return;
    }
    for (i = 0; i < 8; i++)
        for (j = 0; j < 16; j++) {
            int32_t n = 0, a, b, c = o[i] >> j & 1;
            for (a = -1; a <= 1; a++)
                for (b = -1; b <= 1; b++)
                    n += (a || b) && (o[(i + a) & 7] >> ((j + b) & 15) & 1);
            c = n == 3 || (n == 2 && c) || (rule == 1 && n == 6 && !c);
            cmp_ce.g[i] = (uint16_t)((cmp_ce.g[i] & ~(1u << j)) | (uint32_t)c << j);
            live += c;
        }
    for (i = 0; i < 8; i++)
        same &= cmp_ce.g[i] == cmp_ce.g2[i];                      /* figé, ou qui clignote entre 2 états */
    memcpy(cmp_ce.g2, cmp_ce.g1, sizeof cmp_ce.g2);
    memcpy(cmp_ce.g1, cmp_ce.g, sizeof cmp_ce.g1);
    cmp_ce.still = same ? cmp_ce.still + 1 : 0;
    if (live < 4 || cmp_ce.still > 3)
        cmp_cell_on();
}
static void cmp_cell(void)
{
    static const int8_t row[8] = {0, 7, 4, 9, 14, 11, 16, 18};
    int32_t every = 32 >> (cmp_p[1] / 26), col = cmp_step & 15, i, n = 0;
    if (cmp_step && cmp_step % every == 0)
        cmp_life(cmp_p[0] / 32);
    for (i = 0; i < 8 && n < 3; i++)                    /* 3 notes par pas au plus */
        if (cmp_ce.g[i] >> col & 1) {
            cmp_play(cmp_note(row[i]), col % 4 ? 85 : 120, 1, 128 + (i & 1 ? 90 : -90) * (i > 1));
            n++;
        }
}
