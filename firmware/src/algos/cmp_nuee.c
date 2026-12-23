/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * NUEE — composition MELODIE (Boids)
 * ============================================================================================
 * Idée       6 oiseaux volent ensemble : la hauteur dans le ciel donne la note, la position donne le panoramique.
 * Calcul     Trois règles par oiseau : cohésion, alignement, séparation ; les bords repoussent. Chacun chante à
 *            son propre rythme : tous les 3, 5, 4, 7, 6 ou 8 pas. Correspondance avec les notes : maison.
 * Auteur     C. Reynolds (1987) ; T. Blackwell et M. Young (l'usage musical, 2004).
 * Source 1   C. Reynolds, « Flocks, Herds, and Schools: A Distributed Behavioral Model », SIGGRAPH 1987
 * Source 2   T. Blackwell, M. Young, « Self-organised music », Organised Sound 9, 2004 : https://eprints-gro.gold.ac.uk/106/1/OSYoung04.pdf
 * Potard A   COHESION
 * Potard B   SEPARATION
 * Potard C   VITESSE
 * Sur FM-1   96 octets ; 36 comparaisons, 172 fois par seconde. */

static struct { int32_t bx[6], by[6], vx[6], vy[6]; } cmp_bo;           /* positions 0 .. 65535, vitesses par passage */
static void cmp_fly(void)                                 /* une fois tous les 8 blocs (172 fois par seconde) */
{
    int32_t i, j, mx = 0, my = 0, wx = 0, wy = 0, lim = 60 + cmp_p[2] * 8, near = 2500 + cmp_p[1] * 90;
    for (i = 0; i < 6; i++) {
        mx += cmp_bo.bx[i] / 6;
        my += cmp_bo.by[i] / 6;
        wx += cmp_bo.vx[i] / 6;
        wy += cmp_bo.vy[i] / 6;
    }
    for (i = 0; i < 6; i++) {
        int32_t ax = (mx - cmp_bo.bx[i]) / 64 * cmp_p[0] / 1024 + (wx - cmp_bo.vx[i]) / 24, ay = (my - cmp_bo.by[i]) / 64 * cmp_p[0] / 1024 + (wy - cmp_bo.vy[i]) / 24;
        for (j = 0; j < 6; j++) {
            int32_t dx = cmp_bo.bx[i] - cmp_bo.bx[j], dy = cmp_bo.by[i] - cmp_bo.by[j];
            if (j != i && dx < near && dx > -near && dy < near && dy > -near) {
                ax += (dx < 0 ? -1 : 1) * (near - (dx < 0 ? -dx : dx)) * cmp_p[1] / 40000;
                ay += (dy < 0 ? -1 : 1) * (near - (dy < 0 ? -dy : dy)) * cmp_p[1] / 40000;
            }
        }
        if (cmp_bo.bx[i] < 9000) ax += lim / 12 + 1;         /* les bords repoussent */
        if (cmp_bo.bx[i] > 56000) ax -= lim / 12 + 1;
        if (cmp_bo.by[i] < 9000) ay += lim / 12 + 1;
        if (cmp_bo.by[i] > 56000) ay -= lim / 12 + 1;
        cmp_bo.vx[i] = clamp(cmp_bo.vx[i] + ax + cmp_u(lim / 8 + 2) - lim / 16, -lim, lim);
        cmp_bo.vy[i] = clamp(cmp_bo.vy[i] + ay + cmp_u(lim / 8 + 2) - lim / 16, -lim, lim);
        cmp_bo.bx[i] = clamp(cmp_bo.bx[i] + cmp_bo.vx[i], 0, 65535);
        cmp_bo.by[i] = clamp(cmp_bo.by[i] + cmp_bo.vy[i], 0, 65535);
    }
}

static void cmp_nuee_on(void)
{
    int32_t i;
    for (i = 0; i < 6; i++) {
        cmp_bo.bx[i] = 8000 + cmp_u(50000);
        cmp_bo.by[i] = 8000 + cmp_u(50000);
        cmp_bo.vx[i] = cmp_u(300) - 150;
        cmp_bo.vy[i] = cmp_u(300) - 150;
    }
}
static void cmp_nuee(void)
{
    static const uint8_t per[6] = {3, 5, 4, 7, 6, 8};
    int32_t i;
    for (i = 0; i < 6; i++)
        if (cmp_step % per[i] == i % per[i])
            cmp_play(cmp_note(cmp_bo.by[i] / 2979), cmp_step % 4 ? 80 : 110, 1, cmp_bo.bx[i] >> 8);
}
