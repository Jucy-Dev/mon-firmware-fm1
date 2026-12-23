/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Les algos de COMPOSITION (cmp_*.c, un fichier par algo) : ils ne fabriquent pas de son, ils choisissent les notes. Une composition joue avec
 * le timbre en cours. Une décision par pas (une double croche du séquenceur) : le coût est négligeable.
 *
 * Trois potards A B C, 0 .. 127, dans cmp_p[]. L'hôte (le séquenceur) fournit cmp_play() et cmp_drum(), appelle on() au démarrage, step()
 * à chaque pas, et tick() 172 fois par seconde (tous les 8 blocs). Entiers, mémoire statique, coût borné. */
#ifndef CMP_H
#define CMP_H
#define CMP_REST (-99)                                  /* un silence, dans les listes de degrés */

static int32_t cmp_p[3];                                /* les potards */
static int32_t cmp_step;                                /* le pas en cours, depuis le démarrage */
static int32_t cmp_seed = 1;                            /* le hasard : remis à la même valeur à chaque démarrage */

enum { CMP_KICK, CMP_SNARE };
/* fournis par l'hôte ; len en pas, pan 0 gauche .. 255 droite */
static void cmp_play(int32_t note, int32_t vel, int32_t len, int32_t pan);
static void cmp_drum(int32_t what, int32_t vel, int32_t pan);

typedef struct {
    const char *name;
    void (*on)(void);
    void (*step)(void);
    void (*tick)(void);        /* facultatif */
} cmp_t;

static int32_t cmp_u(int32_t n) { return (int32_t)(((noise32(&cmp_seed) >> 16) * (uint32_t)n) >> 16); }     /* tirage 0 .. n - 1 */
/* un degré de la gamme phrygienne de do (sombre, courante en tekno) -> note MIDI ; degré 0 = do 3 (48) */
static int32_t cmp_note(int32_t deg)
{
    static const uint8_t sc[7] = {0, 1, 3, 5, 7, 8, 10};
    int32_t d = deg + 70;
    return 48 + (d / 7 - 10) * 12 + sc[d % 7];
}
#endif
