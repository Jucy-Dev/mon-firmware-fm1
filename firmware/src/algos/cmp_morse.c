/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * MORSE — composition RYTHME (suite de Thue-Morse)
 * ============================================================================================
 * Idée       Un groove cassé qui a l'air joué et ne se répète jamais. Sans hasard : toujours le même.
 * Calcul     t(n) = parité du nombre de 1 dans n écrit en binaire (0 1 1 0 1 0 0 1...), lue à trois échelles pour
 *            placer trois sons ; en base 3 : somme des chiffres modulo 3. Pas de lecture multiple de 3 : la suite
 *            y est déséquilibrée (D. Newman, 1969).
 * Année      1851, 1906 et 1921
 * Auteur     Eugène Prouhet, Axel Thue et Marston Morse.
 * Source 1   Thue-Morse sequence : https://en.wikipedia.org/wiki/Thue%E2%80%93Morse_sequence
 * Source 2   J. Shallit, université de Waterloo (PDF) : https://cs.uwaterloo.ca/~shallit/Talks/piday2.pdf
 * Potard A   LECTURE : un pas sur 1, 5, 7 ou 11
 * Potard B   METAL : densité du 3e son
 * Potard C   BASE : binaire, puis ternaire au-delà de 64
 * Sur FM-1   8 octets. Kick, caisse, et le timbre en cours à la place du métal. */

static struct { int32_t n, base3; } cmp_mo;            /* pour l'écran */
static int32_t cmp_parity(uint32_t n)
{
    n ^= n >> 16;
    n ^= n >> 8;
    n ^= n >> 4;
    n ^= n >> 2;
    return (int32_t)((n ^ (n >> 1)) & 1u);
}
static void cmp_morse(void)
{
    static const uint8_t lect[4] = {1, 5, 7, 11};
    uint32_t s = (uint32_t)cmp_step, n = s * lect[cmp_p[0] / 32], k, d = 0;
    int32_t a = cmp_parity(n), b = cmp_parity(n / 2u), c = cmp_parity(n / 4u), kick, sn, me;
    cmp_mo.n = (int32_t)n;
    cmp_mo.base3 = cmp_p[2] >= 64;
    if (!cmp_mo.base3) {
        kick = a && (b || !(s & 3u));
        sn = !a && !b && c;
        me = a != c;
    } else {
        for (k = n; k; k /= 3u)                         /* 21 tours au plus */
            d += k % 3u;
        kick = d % 3u == 0 && !(s & 1u && a);
        sn = d % 3u == 1 && b;
        me = d % 3u == 2 || (d % 3u == 1 && !b);
    }
    if (cmp_p[1] < 40)
        me = me && c;
    else if (cmp_p[1] > 95)
        me = me || (!kick && !sn);
    if (kick)
        cmp_drum(CMP_KICK, c ? 127 : 93, 128);
    if (sn)
        cmp_drum(CMP_SNARE, 120, 110);
    if (me)
        cmp_play(72, b ? 120 : 75, 1, a ? 210 : 45);
}
