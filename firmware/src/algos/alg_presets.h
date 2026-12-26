/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Écrit par : python3 proto/maquette/liste.py --firmware firmware/src/algos/alg_presets.h. Un preset nu par algo, pour l'entendre avec
 * l'interface de Felucca. Inclus deux fois par eng_sfx.c. Ajout à la fin seulement : le rang est sauvegardé.
 *         nom, n° dans ALGS[], A, B, C, ATK, DEC, SUS, REL, PITCH, balayage (1..3 = A..C), jusqu'où, REVERB */
ALG_PRESET("LOGIC", 0, 45, 0, 127, 8, 60, 127, 45, 64, 2, 127, 25)   /* 4 OPS */
ALG_PRESET("WALSH", 1, 0, 20, 0, 8, 60, 127, 45, 64, 1, 127, 20)   /* CRANS */
ALG_PRESET("BYTEBEAT", 2, 0, 40, 40, 8, 60, 127, 45, 64, 2, 100, 15)   /* FRACTAL */
ALG_PRESET("FBAM", 3, 0, 0, 0, 8, 60, 127, 45, 64, 1, 127, 20)   /* DERAILLE */
ALG_PRESET("FEEDFM", 4, 0, 32, 60, 8, 60, 127, 45, 64, 1, 127, 30)   /* CHAOS */
ALG_PRESET("MODFM", 5, 30, 0, 0, 8, 60, 127, 45, 64, 2, 127, 30)   /* OUVERTE */
ALG_PRESET("DSF", 6, 24, 0, 0, 8, 60, 127, 45, 64, 2, 127, 25)   /* RAYON */
ALG_PRESET("VPS", 7, 64, 5, 0, 8, 60, 127, 45, 64, 2, 127, 20)   /* TORDU */
ALG_PRESET("FOLD", 8, 20, 20, 0, 3, 70, 110, 45, 32, 1, 115, 20)   /* PLIEE */
ALG_PRESET("TERRAIN", 9, 5, 10, 0, 8, 60, 127, 45, 64, 1, 110, 25)   /* ORBITE */
ALG_PRESET("ADDITIF", 10, 0, 100, 0, 60, 60, 127, 90, 64, 1, 90, 70)   /* BOURDON */
ALG_PRESET("VOSIM", 11, 10, 40, 60, 8, 60, 127, 45, 32, 1, 120, 20)   /* ROBOT */
ALG_PRESET("CROISEE", 12, 0, 110, 0, 60, 60, 127, 90, 64, 1, 127, 80)   /* VENT */
ALG_PRESET("GENDYN", 13, 25, 6, 90, 8, 60, 127, 45, 64, 1, 90, 30)   /* RESPIRE */
ALG_PRESET("RUNGLER", 14, 18, 60, 60, 8, 60, 127, 45, 96, 0, 0, 30)   /* BIPS */
ALG_PRESET("PULSAR", 15, 4, 45, 0, 60, 60, 127, 90, 96, 1, 110, 50)   /* FUSION */
ALG_PRESET("BANDES", 16, 0, 120, 0, 0, 74, 40, 60, 64, 0, 0, 40)   /* BARRE */
ALG_PRESET("KARPLUS", 17, 0, 124, 0, 0, 74, 40, 60, 64, 0, 0, 40)   /* CORDE */
ALG_PRESET("MESH", 18, 90, 0, 0, 0, 74, 40, 60, 32, 3, 127, 20)   /* PEAU */
ALG_PRESET("PHISEM", 19, 110, 30, 20, 8, 60, 127, 45, 64, 0, 0, 15)   /* MARACAS */
ALG_PRESET("SUBHARM", 20, 100, 40, 0, 60, 60, 127, 90, 127, 0, 0, 60)   /* DESSOUS */
ALG_PRESET("LORENZ", 21, 45, 100, 50, 60, 60, 127, 90, 64, 0, 0, 90)   /* RESPIRE */
ALG_PRESET("LENIA", 22, 40, 100, 0, 60, 60, 127, 90, 64, 0, 0, 90)   /* ABYSSE */
ALG_PRESET("LARSEN", 23, 40, 20, 0, 8, 60, 127, 45, 64, 1, 110, 30)   /* ACCROCHE */
ALG_PRESET("SYRINX", 24, 40, 70, 0, 8, 60, 127, 45, 127, 1, 100, 40)   /* MERLE */
ALG_PRESET("RESSORT", 25, 120, 60, 0, 0, 74, 40, 60, 64, 0, 0, 30)   /* PIOU */
ALG_PRESET("HEXA", 26, 64, 90, 0, 0, 74, 40, 60, 64, 0, 0, 25)   /* CYMBALE */
ALG_PRESET("SPIRALE", 27, 95, 100, 0, 60, 60, 127, 90, 96, 0, 0, 50)   /* MONTEE */
ALG_PRESET("SYNC", 28, 10, 0, 0, 8, 60, 127, 45, 64, 1, 120, 20)   /* DECHIRE */
ALG_PRESET("POKEY", 29, 5, 25, 0, 0, 42, 60, 22, 64, 0, 0, 10)   /* PUCE */
