/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Écrit par : python3 proto/maquette/liste.py --interface firmware/src/tox_list.h build/proto/maquette/gains.json. Ne pas modifier :
 * les textes et les presets se changent dans liste.py. Police : Tiny5 (Stefan Schmidt, OFL 1.1). */
enum { TV_ACID, TV_FM, TV_MASK, TV_NOISE, TV_LOGIC, TV_WALSH, TV_BYTE, TV_FBAM, TV_FEEDFM, TV_MODFM, TV_DSF, TV_VPS, TV_FOLD, TV_TERRAIN, TV_ADDITIVE, TV_VOSIM, TV_CROISEE, TV_GENDYN, TV_RUNGLER, TV_PULSAR, TV_BANDES, TV_KARPLUS, TV_MESH, TV_PHISEM, TV_SUBHARM, TV_LORENZ, TV_LENIA, TV_LARSEN, TV_SYRINX, TV_RESSORT, TV_HEXA, TV_SPIRALE, TV_SYNC, TV_POKEY };
enum { TOX_N = 34 };
/* preset propre : nom, A B C, enveloppe (-1 : celle de la chaîne), chaîne (preset TOXIC, -1 : l'algo nu), balayage (0..2, -1), jusqu'où,
 * PITCH, boucle, REVERB */
static const tox_own_t TOX_OWN[] = {
    {"4 OPS", {45, 0, 127}, 1, -1, 1, 127, 0, 2, 25},
    {"TOLE", {71, 0, 127}, 4, -1, -1, 0, 0, 1, 25},
    {"CONSOLE", {32, 43, 60}, 0, -1, -1, 0, 0, 0, 10},
    {"RADIO", {99, 110, 127}, 1, -1, 0, 60, 12, 10, 45},
    {"LOGICRI", {58, 100, 127}, -1, 2, 0, 110, 12, 0, 20},
    {"CRANS", {0, 20, 0}, 1, -1, 0, 127, 0, 2, 20},
    {"ORGUE 8B", {40, 70, 60}, 1, -1, -1, 0, 0, 4, 45},
    {"CREUX", {18, 10, 0}, 0, -1, -1, 0, 0, 0, 25},
    {"GRAVE 8B", {30, 60, 20}, 3, -1, 1, 120, -12, 11, 15},
    {"PICOTE", {110, 15, 90}, 0, -1, -1, 0, 12, 1, 40},
    {"FOULE", {70, 127, 127}, 2, -1, 0, 20, 0, 10, 80},
    {"FRACTAL", {0, 40, 40}, 1, -1, 1, 100, 0, 2, 15},
    {"MORCEAU", {36, 60, 60}, 1, -1, -1, 0, 24, 3, 20},
    {"GLITCH", {85, 30, 80}, 0, -1, -1, 0, 12, 0, 10},
    {"BYTECRI", {55, 30, 60}, -1, 2, -1, 0, 12, 0, 15},
    {"DERAILLE", {0, 0, 0}, 1, -1, 0, 127, 0, 2, 20},
    {"CREUSE", {95, 0, 0}, 1, -1, 1, 127, 0, 2, 30},
    {"CHAUDE", {60, 0, 0}, 3, -1, -1, 0, -12, 11, 10},
    {"ROBOT", {90, 40, 127}, 0, -1, -1, 0, 0, 0, 20},
    {"CHAOS", {0, 32, 60}, 1, -1, 0, 127, 0, 10, 30},
    {"BRUITEE", {85, 71, 90}, 4, -1, -1, 0, 0, 12, 35},
    {"DECHIRE", {125, 50, 115}, 4, -1, 1, 100, -12, 12, 25},
    {"SCIE FM", {62, 32, 20}, 3, -1, -1, 0, -12, 11, 10},
    {"OUVERTE", {30, 0, 0}, 1, -1, 1, 127, 0, 2, 30},
    {"CLOCHE", {50, 60, 60}, 4, -1, -1, 0, 12, 4, 55},
    {"VERRE FM", {110, 90, 30}, 0, -1, -1, 0, 0, 0, 35},
    {"RAYON", {24, 0, 0}, 1, -1, 1, 127, 0, 2, 25},
    {"DURE", {83, 90, 20}, 4, -1, -1, 0, 0, 1, 45},
    {"AIGUILLE", {59, 120, 0}, 0, -1, -1, 0, 12, 0, 20},
    {"TORDU", {64, 5, 0}, 1, -1, 1, 127, 0, 2, 20},
    {"NET", {64, 5, 127}, 1, -1, 1, 127, 0, 2, 30},
    {"BASSE CZ", {100, 12, 0}, 3, -1, 0, 5, -12, 11, 15},
    {"VPSACID", {15, 60, 0}, -1, 8, 1, 110, 12, 0, 15},
    {"PLIEE", {20, 20, 0}, 3, -1, 0, 115, -12, 11, 20},
    {"POINTUE", {70, 70, 120}, 3, -1, -1, 0, -12, 11, 20},
    {"OMBRE", {60, 0, 30}, 2, -1, 1, 127, 0, 10, 70},
    {"GRINCE", {110, 40, 60}, 0, -1, -1, 0, 12, 0, 20},
    {"ORBITE", {5, 10, 0}, 1, -1, 0, 110, 0, 2, 25},
    {"VOYAGE", {75, 30, 70}, 1, -1, -1, 0, 12, 3, 40},
    {"CRETES", {100, 90, 40}, 4, -1, -1, 0, 0, 1, 35},
    {"VALLEE", {45, 60, 45}, 2, -1, 1, 10, 0, 10, 80},
    {"BOURDON", {0, 100, 0}, 2, -1, 0, 90, 0, 10, 70},
    {"GLAS", {62, 105, 40}, 3, -1, -1, 0, 12, 11, 90},
    {"GONG", {120, 115, 14}, 2, -1, -1, 0, 0, 10, 100},
    {"ROBOT", {10, 40, 60}, 1, -1, 0, 120, -12, 2, 20},
    {"NASAL", {72, 60, 50}, 1, -1, -1, 0, -12, 4, 30},
    {"CANARD", {95, 25, 70}, 0, -1, -1, 0, 0, 0, 15},
    {"VOXCRI", {100, 40, 40}, -1, 2, 0, 60, 0, 0, 20},
    {"VENT", {0, 110, 0}, 2, -1, 0, 127, 0, 10, 80},
    {"HABITE", {20, 105, 64}, 2, -1, 0, 110, 0, 10, 80},
    {"BRASIER", {64, 95, 127}, 2, -1, 0, 10, 0, 10, 70},
    {"SOUFFLE", {90, 120, 20}, 0, -1, -1, 0, 0, 0, 40},
    {"RESPIRE", {25, 6, 90}, 1, -1, 0, 90, 0, 2, 30},
    {"ESSAIM", {70, 40, 127}, 1, -1, 1, 127, 12, 2, 30},
    {"INSECTE", {120, 60, 40}, 0, -1, -1, 0, 24, 1, 30},
    {"GENACID", {75, 20, 90}, -1, 8, -1, 0, 12, 0, 15},
    {"BIPS", {18, 60, 60}, 1, -1, -1, 0, 12, 2, 30},
    {"HORLOGE", {10, 45, 127}, 1, -1, 0, 127, 0, 2, 20},
    {"ALARME", {30, 90, 127}, 1, -1, 1, 30, 12, 3, 35},
    {"COUPCRI", {50, 80, 127}, -1, 2, 1, 20, 0, 1, 20},
    {"FUSION", {4, 45, 0}, 2, -1, 0, 110, 12, 10, 50},
    {"NERFS", {72, 30, 40}, 2, -1, 2, 100, 24, 10, 60},
    {"CLICS", {62, 60, 70}, 1, -1, -1, 0, 24, 2, 45},
    {"BARRE", {0, 120, 0}, 4, -1, -1, 0, 0, 4, 40},
    {"BOL", {80, 124, 0}, 4, -1, -1, 0, 0, 4, 70},
    {"FROTTE", {80, 122, 60}, 2, -1, 2, 110, 0, 10, 70},
    {"ALIEN", {127, 120, 0}, 4, -1, -1, 0, 0, 1, 50},
    {"CORDE", {0, 124, 0}, 4, -1, -1, 0, 0, 4, 40},
    {"CASSEE", {0, 118, 0}, 0, -1, 0, 127, 0, 0, 20},
    {"GLITCHEE", {0, 126, 100}, 4, -1, -1, 0, 0, 4, 30},
    {"CAISSE", {127, 90, 0}, 0, -1, -1, 0, -12, 1, 25},
    {"PEAU", {90, 0, 0}, 4, -1, 2, 127, -12, 12, 20},
    {"GONG 2D", {118, 110, 90}, 4, -1, -1, 0, -12, 4, 60},
    {"TENDUE", {60, 60, 60}, 4, -1, -1, 0, 12, 12, 25},
    {"MARACAS", {110, 30, 20}, 1, -1, -1, 0, 0, 2, 15},
    {"GOUTTES", {45, 50, 122}, 1, -1, 1, 110, 0, 2, 60},
    {"GRAVIER", {127, 90, 60}, 0, -1, -1, 0, 0, 1, 20},
    {"DESSOUS", {100, 40, 0}, 2, -1, -1, 0, 24, 10, 60},
    {"MOBILE", {127, 80, 90}, 2, -1, -1, 0, 24, 10, 70},
    {"TRAUTON", {45, 110, 0}, 3, -1, -1, 0, 12, 11, 30},
    {"RESPIRE", {45, 100, 50}, 2, -1, -1, 0, 0, 10, 90},
    {"INSTABLE", {105, 127, 100}, 2, -1, -1, 0, 12, 10, 70},
    {"ABIME", {22, 120, 30}, 2, -1, -1, 0, -12, 10, 100},
    {"ABYSSE", {40, 100, 0}, 2, -1, -1, 0, 0, 10, 90},
    {"VIVANT", {90, 125, 60}, 2, -1, -1, 0, 12, 10, 70},
    {"GLAUQUE", {120, 80, 127}, 2, -1, -1, 0, 0, 10, 100},
    {"ACCROCHE", {40, 20, 0}, 1, -1, 0, 110, 0, 2, 30},
    {"STRIDENT", {105, 70, 0}, 0, -1, -1, 0, 0, 0, 20},
    {"MICRO", {60, 60, 100}, 1, -1, -1, 0, 0, 3, 35},
    {"HURLEUR", {30, 127, 40}, 0, -1, 0, 90, 12, 1, 30},
    {"MERLE", {40, 70, 0}, 1, -1, 0, 100, 24, 2, 40},
    {"CRIQUET", {90, 125, 20}, 0, -1, -1, 0, 24, 1, 30},
    {"CORBEAU", {100, 50, 120}, 1, -1, -1, 0, 0, 2, 30},
    {"JUNGLE", {20, 85, 45}, 1, -1, 0, 127, 24, 4, 60},
    {"PIOU", {120, 60, 0}, 4, -1, -1, 0, 0, 1, 30},
    {"SLINKY", {80, 122, 40}, 4, -1, -1, 0, 0, 4, 45},
    {"PISTOLET", {127, 20, 100}, 0, -1, -1, 0, -12, 0, 20},
    {"RAIL", {45, 126, 127}, 4, -1, 0, 90, 12, 1, 50},
    {"CYMBALE", {64, 90, 0}, 4, -1, -1, 0, 0, 1, 25},
    {"CHARLEY", {64, 127, 30}, 0, -1, -1, 0, 12, 0, 10},
    {"CLOCHE", {64, 20, 0}, 4, -1, -1, 0, 0, 4, 30},
    {"BLINDAGE", {100, 70, 127}, 1, -1, 0, 30, 0, 2, 30},
    {"MONTEE", {95, 100, 0}, 2, -1, -1, 0, 12, 10, 50},
    {"CHUTE", {35, 110, 0}, 2, -1, -1, 0, 12, 10, 60},
    {"SIRENES", {115, 110, 60}, 1, -1, -1, 0, 12, 3, 40},
    {"VERTIGE", {80, 90, 110}, 2, -1, 0, 30, 12, 10, 80},
    {"DECHIRE", {10, 0, 0}, 1, -1, 0, 120, 0, 2, 20},
    {"LEAD", {55, 0, 40}, 0, -1, 0, 100, 12, 0, 20},
    {"FLUTE", {40, 127, 0}, 1, -1, 0, 110, 0, 2, 35},
    {"SYNCACID", {70, 0, 20}, -1, 8, 0, 20, 0, 0, 15},
    {"PUCE", {5, 25, 0}, 0, -1, -1, 0, 0, 0, 10},
    {"BEGAIE", {30, 0, 90}, 1, -1, -1, 0, 0, 2, 15},
    {"MOTEUR", {50, 40, 30}, 3, -1, -1, 0, 0, 11, 15},
    {"TOLE", {75, 60, 0}, 4, -1, -1, 0, 12, 1, 30},
};
/* presets communs : nom, enveloppe, chaîne, boucle, REVERB */
static const tox_common_t TOX_COMMON[] = {
    {"NU", 0, -1, 0, 15},
    {"NAPPE", 2, -1, 10, 80},
    {"ACID", -1, 8, 0, 15},
    {"CRI", -1, 2, 1, 25},
    {"RING", -1, 12, 0, 20},
    {"LASER", -1, 18, 1, 30},
    {"SIRENE", -1, 19, 2, 30},
    {"CRUSH", -1, 13, 0, 15},
};
/* nom, famille, phrase, texte, 3 potards, dessin, algo (-1 : onde d'origine), onde d'origine (1 ACID 2 FM 3 NOISE 4 BITMASK),
 * 1er preset propre, combien, presets communs (bit k), 1er gain */
static const tox_algo_t TOX_ALGOS[TOX_N] = {
    {"ACID", "LEAD",
     "Une scie ou un carr\204 dans un filtre qui couine.",
     "Le son TB-303 : la r\204sonance pouss\204e dans la saturation. Tes cris et tes acids sont ici.",
     {"CUTOFF", "RESO", "DRIVE"}, TV_ACID, -1, 1, 0, 0, 0x00, 0},
    {"FM", "METAL",
     "Une onde en fait vibrer une autre : du m\204tal.",
     "Deux sinus. Le rapport choisit la cloche ou la t\206le, l'indice choisit l'\204clat.",
     {"RATIO", "INDEX", "RING"}, TV_FM, -1, 2, 0, 0, 0x7C, 122},
    {"BITMASK", "LEAD",
     "Un sinus coup\204 en 16 tranches, chacune modifi\204e.",
     "32 masques dessinent l'onde tranche par tranche. SCAN les fait d\204filer \201 l'attaque.",
     {"MASK", "SCAN", "SOUFFLE"}, TV_MASK, -1, 4, 0, 0, 0x7C, 153},
    {"NOISE", "FX",
     "Du bruit blanc sculpt\204 par le filtre.",
     "Vent, vapeur, pluie : pas de note, seulement une couleur.",
     {"CUTOFF", "RESO", "DRIVE"}, TV_NOISE, -1, 3, 0, 0, 0x00, 188},
    {"LOGIC", "FX",
     "Deux ondes m\204lang\204es bit \201 bit : XOR, AND, OR.",
     "Du m\204tal sale de vieille console. L'op\204ration change tout, le rapport accorde ou casse.",
     {"RAPPORT", "OPERAT.", "BITS"}, TV_LOGIC, 0, 0, 0, 5, 0xFF, 203},
    {"WALSH", "LEAD",
     "Une somme d'ondes carr\204es \201 deux valeurs.",
     "Creux, r\205che, primitif. NUMERO balaie comme un filtre par crans.",
     {"NUMERO", "LARGEUR", "DANSE"}, TV_WALSH, 1, 0, 5, 6, 0x7B, 216},
    {"BYTEBEAT", "FX",
     "Une formule de calcul jou\204e comme un son.",
     "8 formules : chacune est d\204j\201 un petit morceau fractal. La note r\203gle la vitesse.",
     {"FORMULE", "DECAL1", "DECAL2"}, TV_BYTE, 2, 0, 11, 4, 0xFF, 228},
    {"FBAM", "LEAD",
     "Une onde dont le volume se module lui-m\205me.",
     "D'abord rond et chaud, puis \202a d\204raille. RETARD creuse le son.",
     {"BOUCLE", "RETARD", "HETERO"}, TV_FBAM, 3, 0, 15, 4, 0xEF, 240},
    {"FEEDFM", "FX",
     "Une FM qui se module avec sa propre sortie.",
     "Peu : une scie. Trop : un bruit qui garde la note. Le chaos arrive vers 90.",
     {"RETRO", "RAPPORT", "INDICE"}, TV_FEEDFM, 4, 0, 19, 4, 0xFF, 251},
    {"MODFM", "LEAD",
     "Une FM lisse : les harmoniques montent ensemble.",
     "Pas de creux ni de retournement : INDICE s'ouvre comme un filtre.",
     {"RAPPORT", "INDICE", "DESACC."}, TV_MODFM, 5, 0, 23, 3, 0xFF, 263},
    {"DSF", "LEAD",
     "Une infinit\204 d'harmoniques en une seule formule.",
     "Tr\203s droit, tr\203s brillant. Hors des nombres entiers, le son devient cloche.",
     {"RAPPORT", "BRILLE", "BATT."}, TV_DSF, 6, 0, 26, 3, 0xFF, 274},
    {"VPS", "LEAD",
     "Un cosinus dont on tord la lecture.",
     "Les timbres Casio CZ avec un axe de plus : un balayage r\204sonant sans filtre.",
     {"PLI", "HAUTEUR", "NET"}, TV_VPS, 7, 0, 29, 4, 0xFF, 285},
    {"FOLD", "LEAD",
     "Une onde dont les sommets se replient.",
     "L'inverse d'un filtre : on part d'un son pur et on ajoute des plis. Lourd dans le grave.",
     {"PLIS", "SYMETRIE", "DURETE"}, TV_FOLD, 8, 0, 33, 4, 0xFF, 297},
    {"TERRAIN", "NAPPE",
     "Un point tourne sur un relief : l'altitude sonne.",
     "Plus l'orbite est large, plus il passe de collines. DERIVE le fait voyager.",
     {"RAYON", "ORBITE", "DERIVE"}, TV_TERRAIN, 9, 0, 37, 4, 0xFF, 309},
    {"ADDITIF", "NAPPE",
     "16 sinus empil\204s, qui d\204rivent peu \201 peu.",
     "Orgue, puis cloche, puis gong quand DERIVE monte. Les aigus meurent d'abord.",
     {"DERIVE", "BRILLE", "EXTINCT."}, TV_ADDITIVE, 10, 0, 41, 3, 0xFF, 321},
    {"VOSIM", "LEAD",
     "Des petites bosses, puis du silence : un nez.",
     "Voix de robot nasale. FORMANT reste en place quand la note change.",
     {"FORMANT", "BOSSES", "CHUTE"}, TV_VOSIM, 11, 0, 44, 4, 0xFF, 332},
    {"CROISEE", "NAPPE",
     "Une voix invisible sculpte du vent ou du feu.",
     "8 filtres copient la bouche d'une voix sur une mati\203re brute. Troublant.",
     {"VOYELLE", "NET", "MATIERE"}, TV_CROISEE, 12, 0, 48, 4, 0xFF, 344},
    {"GENDYN", "FX",
     "L'onde se redessine au hasard \201 chaque tour.",
     "L'id\204e de Xenakis. PAS bas : une note qui respire. PAS haut : un insecte \204lectrique.",
     {"PAS", "DERIVE", "POINTS"}, TV_GENDYN, 13, 0, 52, 4, 0xFF, 356},
    {"RUNGLER", "FX",
     "Deux ondes se bousculent via 8 bits de m\204moire.",
     "Une touche suffit : la s\204quence de bips se fait seule et se r\204p\203te presque.",
     {"HORLOGE", "CHAOS", "COMP."}, TV_RUNGLER, 14, 0, 56, 4, 0xFF, 368},
    {"PULSAR", "FX",
     "Des grains espac\204s : du battement au drone.",
     "Lent, c'est un rythme. Vers 20 grains par seconde, il se fond en note.",
     {"TRAINS", "CYCLES", "TROUS"}, TV_PULSAR, 15, 0, 60, 3, 0xFF, 380},
    {"BANDES", "METAL",
     "Verre, barre ou bol : frapp\204 ou frott\204.",
     "Un \204cho accord\204 pour chaque mode de la mati\203re. ARCHET fait chanter le bol.",
     {"MATIERE", "TENUE", "ARCHET"}, TV_BANDES, 16, 0, 63, 4, 0xBD, 391},
    {"KARPLUS", "METAL",
     "Une corde de bruit qui tourne en rond.",
     "CASSE la transforme en caisse claire. MUTATION la fait glitcher.",
     {"CASSE", "TENUE", "MUTATION"}, TV_KARPLUS, 17, 0, 67, 4, 0xBD, 401},
    {"MESH", "METAL",
     "Une vraie petite peau de 64 points.",
     "TENSION fait s'envoler la note \201 la frappe. Une seule voix \201 la fois.",
     {"TENUE", "TENSION", "ENDROIT"}, TV_MESH, 18, 0, 71, 3, 0x9D, 411},
    {"PHISEM", "METAL",
     "Des grains qui s'entrechoquent dans une coque.",
     "Maracas, gravier, gouttes de verre. Secou\204 \201 la croche.",
     {"DENSITE", "COQUE", "RESO"}, TV_PHISEM, 19, 0, 74, 3, 0x9D, 419},
    {"SUBHARM", "NAPPE",
     "La note divis\204e par 2, 3, 4 : un accord dessous.",
     "Le principe du Trautonium : un accord mineur lourd sous une seule touche.",
     {"VOIX", "SCIE", "MOUVEM."}, TV_SUBHARM, 20, 0, 77, 3, 0x5F, 427},
    {"LORENZ", "NAPPE",
     "Un papillon chaotique pilote toute la nappe.",
     "X ouvre le filtre, Y m\204lange 5 scies, Z agrandit la salle. \200a ne boucle jamais.",
     {"VITESSE", "PROF.", "DESACC."}, TV_LORENZ, 21, 0, 80, 3, 0x52, 436},
    {"LENIA", "NAPPE",
     "Des cr\204atures floues r\203glent 8 harmoniques.",
     "Un jeu de la vie sans tout ou rien. Leurs passages sous les capteurs font le son.",
     {"ESPECE", "VITESSE", "ETIRE"}, TV_LENIA, 22, 0, 83, 3, 0x52, 442},
    {"LARSEN", "FX",
     "Un micro trop pr\203s de son enceinte.",
     "Le sifflement s'accroche, sature, et saute d'une harmonique \201 l'autre quand MICRO bouge.",
     {"HARMON.", "GAIN", "MICRO"}, TV_LARSEN, 23, 0, 86, 4, 0xF7, 448},
    {"SYRINX", "FX",
     "La gorge d'un oiseau : souffler et tendre.",
     "GESTE dessine la syllabe : elle monte, fait une bosse, ou descend. VITESSE la r\204p\203te.",
     {"GESTE", "VITESSE", "RAUQUE"}, TV_SYRINX, 24, 0, 90, 4, 0xFD, 459},
    {"RESSORT", "METAL",
     "Un ressort qu'on frappe : piou.",
     "Les aigus sortent avant les graves. ETIRE replie le son en plusieurs pious.",
     {"DISPERS.", "TENUE", "ETIRE"}, TV_RESSORT, 25, 0, 94, 4, 0xBD, 470},
    {"HEXA", "METAL",
     "La t\206le de la TR-808 : six ondes d\204saccord\204es.",
     "La cymbale de la 808. A 64 : les vrais \204carts. FER la rend plus dure.",
     {"ECART", "COULEUR", "FER"}, TV_HEXA, 26, 0, 98, 4, 0xFF, 480},
    {"SPIRALE", "NAPPE",
     "Une mont\204e qui ne finit jamais.",
     "Au milieu, elle s'arr\205te. \177 gauche, elle descend. INTERV. resserre les voix.",
     {"VITESSE", "BRILLE", "INTERV."}, TV_SPIRALE, 27, 0, 102, 4, 0xFB, 492},
    {"SYNC", "LEAD",
     "Une onde forc\204e de red\204marrer par une autre.",
     "TENSION d\204chire le son sans changer la note. ROND l'adoucit, ECART l'\204paissit.",
     {"TENSION", "ROND", "ECART"}, TV_SYNC, 28, 0, 106, 4, 0xFF, 503},
    {"POKEY", "FX",
     "Le bruit m\204tallique des consoles Atari.",
     "Un faux hasard tr\203s court qui devient une note. Chaque DIVISEUR a son timbre.",
     {"SUITE", "DIVISEUR", "DEFILE"}, TV_POKEY, 29, 0, 110, 4, 0xFF, 515},
};
/* l'ordre du potard ALGORITHM : rang -> place dans TOX_ALGOS (la place, elle, est enregistrée) */
static const uint8_t TOX_ORDER[TOX_N] = {0, 32, 11, 10, 9, 12, 7, 5, 2, 15, 14, 13, 24, 25, 26, 16, 31, 1, 20, 21, 29, 22, 30, 23, 4, 33, 6, 18, 19, 8, 27, 17, 28, 3};
/* niveau de chaque preset, Q8 (mesuré par faire.sh essais) */
static const uint16_t TOX_GAIN[527] = {
    225, 230, 644, 149, 121, 110, 119, 120, 121, 91, 189, 105, 119, 296, 113, 125, 131, 99, 204, 98, 121, 125, 92, 81,
    82, 88, 253, 193, 263, 248, 634, 475, 313, 309, 281, 211, 456, 162, 109, 342, 119, 421, 202, 206, 382, 186, 132, 319,
    131, 114, 114, 110, 114, 115, 129, 133, 107, 125, 182, 115, 117, 122, 115, 119, 120, 118, 117, 163, 244, 154, 135, 93,
    98, 218, 106, 91, 274, 124, 107, 243, 88, 250, 150, 394, 145, 142, 255, 99, 109, 727, 147, 129, 237, 99, 93, 142,
    181, 105, 159, 207, 150, 188, 236, 204, 196, 88, 121, 77, 126, 93, 87, 128, 122, 81, 97, 83, 126, 86, 78, 85,
    93, 77, 108, 142, 166, 139, 124, 158, 227, 127, 266, 129, 161, 131, 120, 120, 132, 123, 188, 253, 244, 154, 136, 212,
    166, 301, 144, 306, 114, 303, 185, 231, 119, 188, 211, 171, 186, 545, 283, 487, 501, 534, 269, 408, 238, 163, 283, 466,
    272, 237, 202, 227, 764, 438, 402, 166, 208, 519, 565, 192, 421, 366, 490, 115, 326, 188, 214, 123, 391, 363, 201, 274,
    655, 377, 375, 659, 330, 269, 537, 372, 801, 467, 381, 187, 154, 125, 205, 206, 179, 278, 123, 413, 201, 243, 144, 110,
    292, 391, 284, 322, 535, 514, 361, 477, 372, 213, 442, 269, 473, 253, 366, 207, 611, 1024, 239, 683, 389, 452, 460, 133,
    251, 212, 158, 276, 221, 305, 115, 441, 301, 146, 107, 172, 144, 134, 114, 198, 336, 116, 335, 189, 244, 190, 110, 189,
    454, 457, 308, 493, 132, 490, 217, 337, 211, 118, 154, 329, 512, 204, 391, 120, 426, 197, 240, 145, 109, 138, 174, 128,
    115, 148, 187, 114, 302, 186, 274, 123, 105, 132, 155, 282, 171, 173, 267, 115, 306, 188, 272, 130, 107, 140, 133, 146,
    184, 140, 227, 119, 326, 193, 221, 127, 108, 457, 470, 667, 323, 521, 125, 344, 204, 334, 190, 115, 292, 331, 345, 248,
    297, 683, 128, 433, 208, 402, 186, 115, 237, 174, 807, 155, 127, 240, 114, 320, 186, 240, 118, 106, 214, 186, 342, 118,
    227, 248, 119, 305, 194, 253, 148, 111, 149, 119, 141, 308, 157, 208, 117, 358, 190, 219, 129, 108, 579, 678, 830, 524,
    312, 243, 764, 397, 656, 354, 131, 1024, 1024, 348, 1024, 850, 170, 668, 280, 726, 135, 615, 422, 465, 558, 322, 121, 492,
    198, 318, 117, 625, 721, 702, 405, 139, 421, 227, 124, 1024, 986, 901, 1024, 208, 771, 345, 136, 330, 424, 195, 317, 539,
    136, 547, 223, 171, 578, 391, 604, 526, 196, 172, 468, 368, 337, 429, 229, 180, 120, 116, 194, 155, 159, 131, 150, 246,
    363, 127, 113, 345, 478, 261, 303, 353, 170, 530, 277, 321, 648, 126, 570, 616, 542, 642, 531, 282, 668, 452, 586, 135,
    277, 215, 370, 221, 382, 967, 120, 331, 197, 247, 264, 116, 228, 246, 213, 308, 205, 276, 316, 189, 350, 139, 108, 143,
    233, 137, 117, 167, 223, 115, 318, 188, 237, 134, 108, 123, 112, 107, 143, 126, 178, 114, 308, 185, 203, 112, 105,
};
/* la police : avance, puis 11 rangées, la ligne de base sous la 8e (bit 1 = 1re colonne) ; codes 32 .. 126 puis les accents (À Ç à ç è é ê ô) */
#define TOX_FN 103u
static const uint8_t TOX_FONT[TOX_FN][12] = {
    {2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /*   */
    {2, 0, 0, 0, 2, 2, 2, 0, 2, 0, 0, 0},   /* ! */
    {4, 0, 0, 0, 10, 10, 0, 0, 0, 0, 0, 0},   /* " */
    {6, 0, 0, 0, 20, 62, 20, 62, 20, 0, 0, 0},   /* # */
    {4, 0, 0, 0, 6, 8, 4, 0, 4, 0, 0, 0},   /* $ */
    {5, 0, 0, 0, 0, 18, 8, 4, 18, 0, 0, 0},   /* % */
    {5, 0, 0, 0, 4, 10, 4, 10, 20, 0, 0, 0},   /* & */
    {2, 0, 0, 0, 2, 2, 0, 0, 0, 0, 0, 0},   /* ' */
    {3, 0, 0, 0, 4, 2, 2, 2, 4, 0, 0, 0},   /* ( */
    {3, 0, 0, 0, 2, 4, 4, 4, 2, 0, 0, 0},   /* ) */
    {4, 0, 0, 0, 4, 14, 4, 10, 0, 0, 0, 0},   /*  */
    {4, 0, 0, 0, 0, 4, 14, 4, 0, 0, 0, 0},   /* + */
    {2, 0, 0, 0, 0, 0, 0, 0, 2, 2, 0, 0},   /* , */
    {4, 0, 0, 0, 0, 0, 14, 0, 0, 0, 0, 0},   /* - */
    {2, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0},   /* . */
    {3, 0, 0, 0, 4, 4, 2, 2, 2, 0, 0, 0},   /*  */
    {4, 0, 0, 0, 4, 10, 10, 10, 4, 0, 0, 0},   /* 0 */
    {4, 0, 0, 0, 4, 6, 4, 4, 4, 0, 0, 0},   /* 1 */
    {4, 0, 0, 0, 6, 8, 4, 2, 14, 0, 0, 0},   /* 2 */
    {4, 0, 0, 0, 6, 8, 4, 8, 6, 0, 0, 0},   /* 3 */
    {4, 0, 0, 0, 8, 12, 10, 14, 8, 0, 0, 0},   /* 4 */
    {4, 0, 0, 0, 14, 2, 6, 8, 6, 0, 0, 0},   /* 5 */
    {4, 0, 0, 0, 12, 2, 6, 10, 4, 0, 0, 0},   /* 6 */
    {4, 0, 0, 0, 14, 8, 4, 4, 4, 0, 0, 0},   /* 7 */
    {4, 0, 0, 0, 4, 10, 4, 10, 4, 0, 0, 0},   /* 8 */
    {4, 0, 0, 0, 4, 10, 12, 8, 6, 0, 0, 0},   /* 9 */
    {2, 0, 0, 0, 0, 2, 0, 0, 2, 0, 0, 0},   /* : */
    {2, 0, 0, 0, 0, 2, 0, 0, 2, 2, 0, 0},   /* ; */
    {4, 0, 0, 0, 8, 4, 2, 4, 8, 0, 0, 0},   /* < */
    {4, 0, 0, 0, 0, 14, 0, 14, 0, 0, 0, 0},   /* = */
    {4, 0, 0, 0, 2, 4, 8, 4, 2, 0, 0, 0},   /* > */
    {4, 0, 0, 0, 6, 8, 4, 0, 4, 0, 0, 0},   /* ? */
    {4, 0, 0, 0, 6, 8, 4, 0, 4, 0, 0, 0},   /* @ */
    {5, 0, 0, 0, 12, 18, 30, 18, 18, 0, 0, 0},   /* A */
    {5, 0, 0, 0, 14, 18, 14, 18, 14, 0, 0, 0},   /* B */
    {5, 0, 0, 0, 12, 18, 2, 18, 12, 0, 0, 0},   /* C */
    {5, 0, 0, 0, 14, 18, 18, 18, 14, 0, 0, 0},   /* D */
    {5, 0, 0, 0, 30, 2, 14, 2, 30, 0, 0, 0},   /* E */
    {5, 0, 0, 0, 30, 2, 14, 2, 2, 0, 0, 0},   /* F */
    {5, 0, 0, 0, 28, 2, 26, 18, 28, 0, 0, 0},   /* G */
    {5, 0, 0, 0, 18, 18, 30, 18, 18, 0, 0, 0},   /* H */
    {2, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0},   /* I */
    {4, 0, 0, 0, 8, 8, 8, 10, 4, 0, 0, 0},   /* J */
    {5, 0, 0, 0, 18, 10, 6, 10, 18, 0, 0, 0},   /* K */
    {5, 0, 0, 0, 2, 2, 2, 2, 30, 0, 0, 0},   /* L */
    {6, 0, 0, 0, 34, 54, 42, 34, 34, 0, 0, 0},   /* M */
    {5, 0, 0, 0, 18, 22, 26, 18, 18, 0, 0, 0},   /* N */
    {5, 0, 0, 0, 12, 18, 18, 18, 12, 0, 0, 0},   /* O */
    {5, 0, 0, 0, 14, 18, 14, 2, 2, 0, 0, 0},   /* P */
    {5, 0, 0, 0, 12, 18, 18, 18, 12, 16, 0, 0},   /* Q */
    {5, 0, 0, 0, 14, 18, 14, 18, 18, 0, 0, 0},   /* R */
    {5, 0, 0, 0, 28, 2, 12, 16, 14, 0, 0, 0},   /* S */
    {4, 0, 0, 0, 14, 4, 4, 4, 4, 0, 0, 0},   /* T */
    {5, 0, 0, 0, 18, 18, 18, 18, 12, 0, 0, 0},   /* U */
    {6, 0, 0, 0, 34, 20, 20, 8, 8, 0, 0, 0},   /* V */
    {6, 0, 0, 0, 42, 42, 42, 20, 20, 0, 0, 0},   /* W */
    {6, 0, 0, 0, 34, 20, 8, 20, 34, 0, 0, 0},   /* X */
    {6, 0, 0, 0, 34, 20, 8, 8, 8, 0, 0, 0},   /* Y */
    {5, 0, 0, 0, 30, 8, 4, 2, 30, 0, 0, 0},   /* Z */
    {3, 0, 0, 0, 6, 2, 2, 2, 6, 0, 0, 0},   /* [ */
    {4, 0, 0, 0, 6, 8, 4, 0, 4, 0, 0, 0},   /*  */
    {3, 0, 0, 0, 6, 4, 4, 4, 6, 0, 0, 0},   /* ] */
    {4, 0, 0, 0, 6, 8, 4, 0, 4, 0, 0, 0},   /* ^ */
    {4, 0, 0, 0, 0, 0, 0, 0, 14, 0, 0, 0},   /* _ */
    {4, 0, 0, 0, 6, 8, 4, 0, 4, 0, 0, 0},   /* ` */
    {4, 0, 0, 0, 0, 12, 10, 10, 12, 0, 0, 0},   /* a */
    {4, 0, 0, 0, 2, 6, 10, 10, 6, 0, 0, 0},   /* b */
    {4, 0, 0, 0, 0, 12, 2, 2, 12, 0, 0, 0},   /* c */
    {4, 0, 0, 0, 8, 12, 10, 10, 12, 0, 0, 0},   /* d */
    {4, 0, 0, 0, 0, 4, 14, 2, 12, 0, 0, 0},   /* e */
    {3, 0, 0, 0, 4, 2, 6, 2, 2, 0, 0, 0},   /* f */
    {4, 0, 0, 0, 0, 12, 10, 10, 12, 6, 0, 0},   /* g */
    {4, 0, 0, 0, 2, 6, 10, 10, 10, 0, 0, 0},   /* h */
    {2, 0, 0, 2, 0, 2, 2, 2, 2, 0, 0, 0},   /* i */
    {3, 0, 0, 4, 0, 4, 4, 4, 4, 2, 0, 0},   /* j */
    {4, 0, 0, 0, 2, 10, 6, 10, 10, 0, 0, 0},   /* k */
    {2, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0},   /* l */
    {6, 0, 0, 0, 0, 30, 42, 42, 42, 0, 0, 0},   /* m */
    {4, 0, 0, 0, 0, 6, 10, 10, 10, 0, 0, 0},   /* n */
    {4, 0, 0, 0, 0, 4, 10, 10, 4, 0, 0, 0},   /* o */
    {4, 0, 0, 0, 0, 6, 10, 10, 6, 2, 0, 0},   /* p */
    {4, 0, 0, 0, 0, 12, 10, 10, 12, 8, 0, 0},   /* q */
    {3, 0, 0, 0, 0, 6, 2, 2, 2, 0, 0, 0},   /* r */
    {4, 0, 0, 0, 0, 12, 6, 8, 6, 0, 0, 0},   /* s */
    {3, 0, 0, 0, 2, 6, 2, 2, 4, 0, 0, 0},   /* t */
    {4, 0, 0, 0, 0, 10, 10, 10, 12, 0, 0, 0},   /* u */
    {4, 0, 0, 0, 0, 10, 10, 4, 4, 0, 0, 0},   /* v */
    {6, 0, 0, 0, 0, 42, 42, 20, 20, 0, 0, 0},   /* w */
    {4, 0, 0, 0, 0, 10, 4, 10, 10, 0, 0, 0},   /* x */
    {4, 0, 0, 0, 0, 10, 10, 10, 4, 2, 0, 0},   /* y */
    {4, 0, 0, 0, 0, 14, 4, 2, 14, 0, 0, 0},   /* z */
    {4, 0, 0, 0, 12, 4, 2, 4, 12, 0, 0, 0},   /* { */
    {2, 0, 0, 0, 2, 2, 2, 2, 2, 0, 0, 0},   /* | */
    {4, 0, 0, 0, 6, 4, 8, 4, 6, 0, 0, 0},   /* } */
    {5, 0, 0, 0, 0, 0, 20, 10, 0, 0, 0, 0},   /* ~ */
    {5, 4, 8, 0, 12, 18, 30, 18, 18, 0, 0, 0},   /* À */
    {5, 0, 0, 0, 12, 18, 2, 18, 12, 8, 4, 0},   /* Ç */
    {4, 0, 2, 4, 0, 12, 10, 10, 12, 0, 0, 0},   /* à */
    {4, 0, 0, 0, 0, 12, 2, 2, 12, 4, 2, 0},   /* ç */
    {4, 0, 2, 4, 0, 4, 14, 2, 12, 0, 0, 0},   /* è */
    {4, 0, 8, 4, 0, 4, 14, 2, 12, 0, 0, 0},   /* é */
    {4, 0, 4, 10, 0, 4, 14, 2, 12, 0, 0, 0},   /* ê */
    {4, 0, 4, 10, 0, 4, 10, 10, 4, 0, 0, 0},   /* ô */
};
