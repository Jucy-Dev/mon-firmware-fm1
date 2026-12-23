/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * MARKOV — composition MELODIE
 * ============================================================================================
 * Idée       Il apprend un riff et le continue à sa façon.
 * Calcul     Chaîne d'ordre variable : on cherche dans le modèle tous les endroits où les 3 dernières notes
 *            apparaissent, et on tire au sort une des suites. Rien trouvé : 2 notes, puis 1. Pas de table de
 *            probabilités : compter les occurrences revient au même.
 * Année      1906, en musique en 1957
 * Auteur     Andreï Markov ; Lejaren Hiller et Leonard Isaacson (Illiac Suite).
 * Source 1   Illiac Suite : https://en.wikipedia.org/wiki/Illiac_Suite
 * Source 2   J. Fernández, F. Vico, « AI Methods in Algorithmic Composition », 2013 (PDF) :
 *            https://arxiv.org/pdf/1402.0585
 * Potard A   MODELE : acid, mental, hypno, ou les notes jouées au clavier (cmp_learn)
 * Potard B   LIBERTE : 3 notes de mémoire (presque une copie) à aucune
 * Potard C   SILENCES ajoutés
 * Sur FM-1   ~100 octets, 32 comparaisons par note au plus. */

static struct { int8_t hist[3], learn[32]; int32_t n; } cmp_mk;
static const int8_t CMP_CORP[3][32] = {
    {0, 0, 7, 0, 2, 0, 9, 0, 6, 0, 7, 4, 0, 14, 0, 2, 0, 0, 7, 0, 2, 0, 9, 0, 6, 0, 7, 4, 0, 14, 9, 2},              /* le riff acid du banc */
    {14, CMP_REST, 14, 15, CMP_REST, 14, CMP_REST, 18, 14, CMP_REST, 13, 14, CMP_REST, 21, CMP_REST, 15, 14, CMP_REST, 14, 15, CMP_REST, 18, CMP_REST, 14, 11, CMP_REST, 14, 13, CMP_REST, 22, 21, CMP_REST},
    {0, CMP_REST, CMP_REST, 4, CMP_REST, 0, CMP_REST, CMP_REST, 5, CMP_REST, 4, CMP_REST, CMP_REST, 1, CMP_REST, CMP_REST, 0, CMP_REST, CMP_REST, 4, CMP_REST, 0, CMP_REST, 7, 5, CMP_REST, 4, CMP_REST, 8, 1, CMP_REST, CMP_REST}};
/* une note du clavier entre dans le modèle « appris » (0 = tout oublier), ramenée à la gamme */
static void cmp_learn(int32_t note)
{
    int32_t d, i;
    if (!note) {
        cmp_mk.n = 0;
        return;
    }
    for (d = -14; d < 28 && cmp_note(d) < note; d++)
        ;
    if (cmp_mk.n == 32) {
        for (i = 0; i < 31; i++)
            cmp_mk.learn[i] = cmp_mk.learn[i + 1];
        cmp_mk.n = 31;
    }
    cmp_mk.learn[cmp_mk.n++] = (int8_t)d;
}
static int32_t cmp_markov_next(const int8_t *c, int32_t n)
{
    int32_t o = clamp(3 - (cmp_p[1] * 4 + cmp_u(127)) / 160, 0, 3), i, k, cnt = 0, pick = 0;
    for (; o >= 0; o--) {
        for (i = 0; i < n; i++) {                       /* le modèle boucle sur lui-même */
            for (k = 0; k < o && c[(i + n - 1 - k) % n] == cmp_mk.hist[k]; k++)
                ;
            if (k == o && cmp_u(++cnt) == 0)            /* tirage équitable parmi les suites, en une passe */
                pick = c[i];
        }
        if (cnt)
            break;
    }
    cmp_mk.hist[2] = cmp_mk.hist[1];
    cmp_mk.hist[1] = cmp_mk.hist[0];
    cmp_mk.hist[0] = (int8_t)pick;
    return pick;
}
static void cmp_markov_on(void) { cmp_mk.hist[0] = cmp_mk.hist[1] = cmp_mk.hist[2] = 0; }
static void cmp_markov(void)
{
    int32_t m = cmp_p[0] / 32, n = m == 3 ? cmp_mk.n : 32, d = n ? cmp_markov_next(m == 3 ? cmp_mk.learn : CMP_CORP[m], n) : CMP_REST;
    if (d != CMP_REST && cmp_u(127) >= cmp_p[2] * 3 / 4)
        cmp_play(cmp_note(d), d >= 9 ? 122 : cmp_step % 4 ? 88 : 118, 1, 128 + (cmp_step & 1 ? 60 : -60));
}
