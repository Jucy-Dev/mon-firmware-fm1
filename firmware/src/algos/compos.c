/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Le registre des algos de COMPOSITION. Ajout à la fin seulement : l'indice sera rangé dans les presets. */
#include "cmp.h"
#include "cmp_markov.c"
#include "cmp_plantes.c"
#include "cmp_marche.c"
#include "cmp_nuee.c"
#include "cmp_cellules.c"
#include "cmp_euclide.c"
#include "cmp_morse.c"

static const cmp_t CMPS[] = {
    {"MARKOV", cmp_markov_on, cmp_markov, 0},
    {"PLANTES", cmp_lsys_on, cmp_lsys, 0},
    {"MARCHE", cmp_marche_on, cmp_marche, 0},
    {"NUEE", cmp_nuee_on, cmp_nuee, cmp_fly},
    {"CELLULES", cmp_cell_on, cmp_cell, 0},
    {"EUCLIDE", 0, cmp_euclide, 0},
    {"MORSE", 0, cmp_morse, 0},
};
