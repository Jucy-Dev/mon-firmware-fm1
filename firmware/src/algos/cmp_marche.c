/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * MARCHE — composition MELODIE (marche sombre)
 * ============================================================================================
 * Idée       Une mélodie sombre qui rampe vers le grave.
 * Calcul     Marche aléatoire : on ne va qu'au degré voisin du mode, avec une force qui ramène vers la
 *            fondamentale. Une pédale tient la fondamentale dessous, toutes les 2 mesures.
 * Auteur     Procédé classique ; I. Xenakis et C. Ames en ont fait un outil de composition. Modes et règles :
 *            maison.
 * Source 1   I. Xenakis, Formalized Music, Pendragon, 1992, ch. 9
 * Source 2   J. Fernández, F. Vico, « AI Methods in Algorithmic Composition: A Comprehensive Survey », 2013 :
 *            https://arxiv.org/pdf/1402.0585
 * Potard A   MODE : phrygien dominant, locrien, mineur harmonique, phrygien
 * Potard B   ATTRACTION vers la fondamentale
 * Potard C   LENTEUR : notes de 1 à 12 doubles croches
 * Sur FM-1   8 octets, deux voix. */

static struct { int32_t deg, next; } cmp_wa;
static void cmp_marche(void)
{
    static const uint8_t mode[4][7] = {{0, 1, 4, 5, 7, 8, 10}, {0, 1, 3, 5, 6, 8, 10}, {0, 2, 3, 5, 7, 8, 11}, {0, 1, 3, 5, 7, 8, 10}};
    int32_t len;
    if (!(cmp_step & 31))
        cmp_play(24, 85, 33, 128);                        /* la pédale, toutes les 2 mesures */
    if (cmp_step < cmp_wa.next)
        return;
    if (cmp_wa.deg <= 0)
        cmp_wa.deg += cmp_u(127) < 105 - cmp_p[1] / 3;            /* sur la fondamentale : y rester, ou repartir */
    else
        cmp_wa.deg += cmp_u(254) < 127 + cmp_p[1] * 6 / 10 ? -1 : 1;
    cmp_wa.deg = clamp(cmp_wa.deg, 0, 11);
    len = (1 + cmp_p[2] / 32) * (1 + cmp_u(3));             /* 1 .. 12 doubles croches */
    if (!cmp_wa.deg)
        len += 2;                                       /* la fondamentale pèse plus longtemps */
    cmp_wa.next = cmp_step + len;
    cmp_play(36 + cmp_wa.deg / 7 * 12 + mode[cmp_p[0] / 32][cmp_wa.deg % 7], cmp_wa.deg ? 100 : 122, len + 1, 128 + cmp_wa.deg * 6 * (cmp_step & 1 ? 1 : -1));
}

static void cmp_marche_on(void) { cmp_wa.deg = cmp_wa.next = 0; }
