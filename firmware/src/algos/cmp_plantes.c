/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * PLANTES — composition MELODIE (L-système)
 * ============================================================================================
 * Idée       Une phrase qui pousse comme une plante : la même figure en petit et en grand.
 * Calcul     Une règle remplace chaque symbole par plusieurs, génération après génération. Une tortue lit la
 *            chaîne : A, B, F = une note ; + et - = monter, descendre de B degrés ; [ et ] = garder, reprendre la
 *            hauteur (une branche). Chaîne coupée à 512 symboles.
 * Année      1968, en musique en 1986
 * Auteur     Aristid Lindenmayer (biologiste) ; Przemysław Prusinkiewicz.
 * Source 1   P. Prusinkiewicz, « Score generation with L-systems », 1986 :
 *            https://www.algorithmicbotany.org/papers/score.icmc86.html
 * Source 2   L-system : https://en.wikipedia.org/wiki/L-system
 * Potard A   PLANTE : algue (suite de Fibonacci), flocon de Koch, courbe du dragon, buisson
 * Potard B   ANGLE : 1 à 5 degrés de la gamme
 * Potard C   POUSSE : 1 à 6 générations
 * Sur FM-1   ~1 Ko pour les deux chaînes. Toujours la même phrase pour le même réglage : rejouable. */

#define CMP_MAXS 512
static struct { char s[2][CMP_MAXS]; int32_t len, pos, cur, built; int8_t stack[8]; uint8_t sp; } cmp_ls;
static const char *cmp_rule(int32_t pl, char c)
{
    switch (pl) {
    case 0: return c == 'A' ? "A+B" : c == 'B' ? "-A" : 0;                                  /* algue de Lindenmayer (suite de Fibonacci) */
    case 1: return c == 'F' ? "F+F-F-F+F" : 0;                                              /* flocon de Koch, angle droit */
    case 2: return c == 'A' ? "A+BF+" : c == 'B' ? "-FA-B" : 0;                             /* courbe du dragon */
    default: return c == 'F' ? "F[+F]F[-F]F" : 0;                                           /* buisson */
    }
}
static void cmp_grow(void)                                /* au changement de réglage : 6 passes de 512 symboles au plus */
{
    int32_t pl = cmp_p[0] / 32, gen = 1 + cmp_p[2] / 22, i, k, w = 0;
    cmp_ls.built = cmp_p[0] / 32 * 1000 + gen;
    cmp_ls.s[0][0] = pl == 1 || pl == 3 ? 'F' : 'A';
    cmp_ls.len = 1;
    for (i = 0; i < gen; i++, w ^= 1) {
        int32_t n = 0;
        for (k = 0; k < cmp_ls.len; k++) {
            const char *r = cmp_rule(pl, cmp_ls.s[w][k]);
            if (!r) {
                if (n < CMP_MAXS)
                    cmp_ls.s[w ^ 1][n++] = cmp_ls.s[w][k];
            } else {
                for (; *r && n < CMP_MAXS; r++)
                    cmp_ls.s[w ^ 1][n++] = *r;
            }
        }
        cmp_ls.len = n;
    }
    if (w)
        memcpy(cmp_ls.s[0], cmp_ls.s[1], (uint32_t)cmp_ls.len);
    cmp_ls.pos = cmp_ls.cur = cmp_ls.sp = 0;
}
static void cmp_lsys(void)
{
    int32_t ang = 1 + cmp_p[1] / 26, i;
    if (cmp_ls.built != cmp_p[0] / 32 * 1000 + 1 + cmp_p[2] / 22)
        cmp_grow();
    for (i = 0; i < 24; i++) {                          /* jusqu'à la prochaine note : 24 symboles au plus par pas */
        char c = cmp_ls.s[0][cmp_ls.pos];
        int32_t br = cmp_ls.sp;
        if (++cmp_ls.pos >= cmp_ls.len)
            cmp_ls.pos = cmp_ls.cur = cmp_ls.sp = 0;                   /* la plante est lue : on recommence */
        if (c == '+') cmp_ls.cur += ang;
        else if (c == '-') cmp_ls.cur -= ang;
        else if (c == '[') { if (cmp_ls.sp < 8) cmp_ls.stack[cmp_ls.sp++] = (int8_t)cmp_ls.cur; }
        else if (c == ']') {
            if (cmp_ls.sp) cmp_ls.cur = cmp_ls.stack[--cmp_ls.sp];
            return;                                     /* fin de branche : un silence */
        } else {
            int32_t d = cmp_ls.cur % 32;                     /* replié en triangle entre -3 et 13 */
            d = d < 0 ? d + 32 : d;
            d = d > 16 ? 32 - d : d;
            cmp_play(cmp_note(d + 4 + (c == 'B' ? 7 : 0) - (d > 12 ? 7 : 0)), c == 'B' || br ? 120 : 92, 1, 128 + (br ? (br & 1 ? 90 : -90) : cmp_step & 1 ? 60 : -60));
            return;
        }
    }
}

static void cmp_lsys_on(void) { cmp_ls.built = 0; }
