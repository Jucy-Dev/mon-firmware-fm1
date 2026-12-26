/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Écrit par : python3 proto/maquette/liste.py --interface firmware/src/tox_list.h build/proto/maquette/gains.json. Ne pas modifier :
 * les textes et les presets se changent dans liste.py. Police : Tiny5 (Stefan Schmidt, OFL 1.1). */
enum { TV_WAVE, TV_SLICES, TV_STEPS, TV_BITS, TV_LONG, TV_POINTS, TV_PARTIALS, TV_TERRAIN, TV_BEND, TV_BANDS, TV_REGISTER, TV_MODES, TV_STRING, TV_SKIN, TV_GRAINS, TV_DIVS, TV_BUTTERFLY, TV_CELLS, TV_MARKOV, TV_LSYS, TV_WALK, TV_BIRDS, TV_GRID, TV_CIRCLES, TV_MORSE, TV_FILTER, TV_FM };
enum { TOX_NT = 27, TOX_NK = 7 };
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
/* preset de composition : nom, A B C, timbre, preset de ce timbre */
static const tox_cown_t TOX_COWN[] = {
    {"HYPNO", {64, 40, 0}, 17, 1},
    {"DEVIE", {0, 45, 0}, 15, 2},
    {"MENTAL", {32, 50, 0}, 4, 1},
    {"FLOCON", {32, 10, 60}, 21, 2},
    {"ALGUE", {0, 30, 100}, 4, 2},
    {"DRAGON", {64, 10, 127}, 7, 3},
    {"BUISSON", {96, 50, 60}, 20, 3},
    {"RAMPE", {96, 7, 36}, 2, 32},
    {"ORIENT", {0, 60, 60}, 16, 3},
    {"LOCRIEN", {32, 90, 80}, 5, 1},
    {"HARMO", {64, 50, 70}, 24, 2},
    {"BIPS VOL", {60, 50, 60}, 4, 1},
    {"GOUTTES", {30, 80, 25}, 23, 1},
    {"CRISTAUX", {90, 40, 45}, 9, 2},
    {"MUTANT", {32, 80, 90}, 18, 0},
    {"BOUCLE", {0, 30, 40}, 17, 3},
    {"SIERPIN", {64, 80, 5}, 5, 2},
    {"13 8 16", {0, 64, 0}, 4, 1},
    {"4 MIN", {64, 64, 60}, 20, 3},
    {"DENSE", {96, 110, 90}, 8, 1},
    {"TERNAIRE", {107, 122, 105}, 18, 3},
    {"CASSE", {0, 64, 0}, 4, 1},
    {"NERVEUX", {32, 70, 0}, 6, 2},
};
/* nom, famille, phrase, texte, 3 potards, dessin, algo (-1 : onde d'origine), onde d'origine (1 ACID 2 FM 3 NOISE 4 BITMASK),
 * 1er preset propre, combien, presets communs (bit k), 1er gain */
static const tox_algo_t TOX_ALGOS[TOX_NT + TOX_NK] = {
    {"ACID", "CLASSIQUE",
     "Une scie ou un carr\203 dans un filtre qui couine.",
     "Le son TB-303 : la r\203sonance pouss\203e dans la saturation. Tes cris et tes acids sont ici.",
     {"CUTOFF", "RESO", "DRIVE"}, TV_FILTER, -1, 1, 0, 0, 0x00, 0},
    {"FM", "CLASSIQUE",
     "Une onde en fait vibrer une autre : du m\203tal.",
     "Deux sinus. Le rapport choisit la cloche ou la t\205le, l'indice choisit l'\203clat.",
     {"RATIO", "INDEX", "RING"}, TV_FM, -1, 2, 0, 0, 0x7C, 122},
    {"BITMASK", "CLASSIQUE",
     "Un sinus coup\203 en 16 tranches, chacune modifi\203e.",
     "32 masques dessinent l'onde tranche par tranche. SCAN les fait d\203filer \200 l'attaque.",
     {"MASK", "SCAN", "SOUFFLE"}, TV_SLICES, -1, 4, 0, 0, 0x7C, 153},
    {"NOISE", "CLASSIQUE",
     "Du bruit blanc sculpt\203 par le filtre.",
     "Vent, vapeur, pluie : pas de note, seulement une couleur.",
     {"CUTOFF", "RESO", "DRIVE"}, TV_FILTER, -1, 3, 0, 0, 0x00, 188},
    {"LOGIC", "NUMERIQUE",
     "Deux ondes m\203lang\203es bit \200 bit : XOR, AND, OR.",
     "Du m\203tal sale de vieille console. L'op\203ration change tout, le rapport accorde ou casse.",
     {"RAPPORT", "OPERAT.", "BITS"}, TV_BITS, 0, 0, 0, 5, 0xFF, 203},
    {"WALSH", "NUMERIQUE",
     "Une somme d'ondes carr\203es \200 deux valeurs.",
     "Creux, r\204che, primitif. NUMERO balaie comme un filtre par crans.",
     {"NUMERO", "LARGEUR", "DANSE"}, TV_STEPS, 1, 0, 5, 6, 0x7B, 216},
    {"BYTEBEAT", "NUMERIQUE",
     "Une formule de calcul jou\203e comme un son.",
     "8 formules : chacune est d\203j\200 un petit morceau fractal. La note r\202gle la vitesse.",
     {"FORMULE", "DECAL 1", "DECAL 2"}, TV_BITS, 2, 0, 11, 4, 0xFF, 228},
    {"FBAM", "NUMERIQUE",
     "Une onde dont le volume se module lui-m\204me.",
     "D'abord rond et chaud, puis \201a d\203raille. RETARD creuse le son.",
     {"BOUCLE", "RETARD", "HETERO"}, TV_WAVE, 3, 0, 15, 4, 0xEF, 240},
    {"FEEDFM", "NUMERIQUE",
     "Une FM qui se module avec sa propre sortie.",
     "Peu : une scie. Trop : un bruit qui garde la note. Le chaos arrive vers 90.",
     {"RETRO", "RAPPORT", "INDICE"}, TV_WAVE, 4, 0, 19, 4, 0xFF, 251},
    {"MODFM", "BRILLANT",
     "Une FM lisse : les harmoniques montent ensemble.",
     "Pas de creux ni de retournement : INDICE s'ouvre comme un filtre.",
     {"RAPPORT", "INDICE", "DESACC."}, TV_WAVE, 5, 0, 23, 3, 0xFF, 263},
    {"DSF", "BRILLANT",
     "Une infinit\203 d'harmoniques en une seule formule.",
     "Tr\202s droit, tr\202s brillant. Hors des nombres entiers, le son devient cloche.",
     {"RAPPORT", "BRILLANT", "BATTEM."}, TV_PARTIALS, 6, 0, 26, 3, 0xFF, 274},
    {"VPS", "BRILLANT",
     "Un cosinus dont on tord la lecture.",
     "Les timbres Casio CZ avec un axe de plus : un balayage r\203sonant sans filtre.",
     {"PLI", "HAUTEUR", "NET"}, TV_BEND, 7, 0, 29, 4, 0xFF, 285},
    {"FOLD", "BRILLANT",
     "Une onde dont les sommets se replient.",
     "L'inverse d'un filtre : on part d'un son pur et on ajoute des plis. Lourd dans le grave.",
     {"PLIS", "SYMETRIE", "DURETE"}, TV_WAVE, 8, 0, 33, 4, 0xFF, 297},
    {"TERRAIN", "BRILLANT",
     "Un point tourne sur un relief : l'altitude sonne.",
     "Plus l'orbite est large, plus il passe de collines. DERIVE le fait voyager.",
     {"RAYON", "ORBITE", "DERIVE"}, TV_TERRAIN, 9, 0, 37, 4, 0xFF, 309},
    {"ADDITIF", "BRILLANT",
     "16 sinus empil\203s, qui d\203rivent peu \200 peu.",
     "Orgue, puis cloche, puis gong quand DERIVE monte. Les aigus meurent d'abord.",
     {"DERIVE", "BRILLANT", "EXTINCT."}, TV_PARTIALS, 10, 0, 41, 3, 0xFF, 321},
    {"VOSIM", "VOIX",
     "Des petites bosses, puis du silence : un nez.",
     "Voix de robot nasale. FORMANT reste en place quand la note change.",
     {"FORMANT", "BOSSES", "CHUTE"}, TV_WAVE, 11, 0, 44, 4, 0xFF, 332},
    {"CROISEE", "VOIX",
     "Une voix invisible sculpte du vent ou du feu.",
     "8 filtres copient la bouche d'une voix sur une mati\202re brute. Troublant.",
     {"VOYELLE", "NETTETE", "MATIERE"}, TV_BANDS, 12, 0, 48, 4, 0xFF, 344},
    {"GENDYN", "CHAOTIQUE",
     "L'onde se redessine au hasard \200 chaque tour.",
     "L'id\203e de Xenakis. PAS bas : une note qui respire. PAS haut : un insecte \203lectrique.",
     {"PAS", "DERIVE", "POINTS"}, TV_POINTS, 13, 0, 52, 4, 0xFF, 356},
    {"RUNGLER", "CHAOTIQUE",
     "Deux ondes se bousculent via 8 bits de m\203moire.",
     "Une touche suffit : la s\203quence de bips se fait seule et se r\203p\202te presque.",
     {"HORLOGE", "CHAOS", "COMPAR."}, TV_REGISTER, 14, 0, 56, 4, 0xFF, 368},
    {"PULSAR", "CHAOTIQUE",
     "Des grains espac\203s : du battement au drone.",
     "Lent, c'est un rythme. Vers 20 grains par seconde, il se fond en note.",
     {"TRAINS", "CYCLES", "TROUS"}, TV_LONG, 15, 0, 60, 3, 0xFF, 380},
    {"BANDES", "METAL",
     "Verre, barre ou bol : frapp\203 ou frott\203.",
     "Un \203cho accord\203 pour chaque mode de la mati\202re. ARCHET fait chanter le bol.",
     {"MATIERE", "TENUE", "ARCHET"}, TV_MODES, 16, 0, 63, 4, 0xBD, 391},
    {"KARPLUS", "METAL",
     "Une corde de bruit qui tourne en rond.",
     "CASSE la transforme en caisse claire. MUTATION la fait glitcher.",
     {"CASSE", "TENUE", "MUTATION"}, TV_STRING, 17, 0, 67, 4, 0xBD, 401},
    {"MESH", "METAL",
     "Une vraie petite peau de 64 points.",
     "TENSION fait s'envoler la note \200 la frappe. Une seule voix \200 la fois.",
     {"TENUE", "TENSION", "ENDROIT"}, TV_SKIN, 18, 0, 71, 3, 0x9D, 411},
    {"PHISEM", "METAL",
     "Des grains qui s'entrechoquent dans une coque.",
     "Maracas, gravier, gouttes de verre. Secou\203 \200 la croche.",
     {"DENSITE", "COQUE", "RESO"}, TV_GRAINS, 19, 0, 74, 3, 0x9D, 419},
    {"SUBHARM", "NAPPE",
     "La note divis\203e par 2, 3, 4 : un accord dessous.",
     "Le principe du Trautonium : un accord mineur lourd sous une seule touche.",
     {"VOIX", "SCIE", "MOUVEM."}, TV_DIVS, 20, 0, 77, 3, 0x5F, 427},
    {"LORENZ", "NAPPE",
     "Un papillon chaotique pilote toute la nappe.",
     "X ouvre le filtre, Y m\203lange 5 scies, Z agrandit la salle. \177a ne boucle jamais.",
     {"VITESSE", "PROFOND.", "DESACC."}, TV_BUTTERFLY, 21, 0, 80, 3, 0x52, 436},
    {"LENIA", "NAPPE",
     "Des cr\203atures floues r\202glent 8 harmoniques.",
     "Un jeu de la vie sans tout ou rien. Leurs passages sous les capteurs font le son.",
     {"ESPECE", "VITESSE", "ETIRE"}, TV_CELLS, 22, 0, 83, 3, 0x52, 442},
    {"MARKOV", "MELODIE",
     "Il apprend un riff et le continue \200 sa fa\201on.",
     "LIBERTE basse : ton riff, \200 peine d\203vi\203. Haute : les m\204mes notes sans la phrase.",
     {"MODELE", "LIBERTE", "SILENCES"}, TV_MARKOV, -1, 0, 0, 3, 0, 0},
    {"PLANTES", "MELODIE",
     "Une phrase qui pousse comme une plante.",
     "Une r\202gle remplace chaque note par plusieurs. La m\204me figure en petit et en grand.",
     {"PLANTE", "ANGLE", "POUSSE"}, TV_LSYS, -1, 0, 3, 4, 0, 0},
    {"MARCHE", "MELODIE",
     "Une m\203lodie sombre qui rampe vers le grave.",
     "Elle ne va qu'\200 la note voisine. ATTRACT. l'emp\204che de s'\203chapper.",
     {"MODE", "ATTRACT.", "LENTEUR"}, TV_WALK, -1, 0, 7, 4, 0, 0},
    {"NUEE", "MELODIE",
     "6 oiseaux : leur vol donne note et panoramique.",
     "Ils se suivent sans se cogner. Les bips passent de gauche \200 droite.",
     {"COHESION", "SEPARE", "VITESSE"}, TV_BIRDS, -1, 0, 11, 3, 0, 0},
    {"CELLULES", "RYTHME",
     "Une boucle de 16 pas qui se r\203\203crit seule.",
     "Chaque case vivante joue. Elles naissent et meurent selon leurs voisines.",
     {"REGLE", "EVOLUT.", "GRAINES"}, TV_GRID, -1, 0, 14, 3, 0, 0},
    {"EUCLIDE", "RYTHME",
     "Trois cercles de longueurs diff\203rentes.",
     "Ils glissent l'un sur l'autre et se retrouvent apr\202s 22 secondes, ou 5 minutes.",
     {"LONGUEUR", "DENSITE", "DECALAGE"}, TV_CIRCLES, -1, 0, 17, 3, 0, 0},
    {"MORSE", "RYTHME",
     "Un groove cass\203 qui ne se r\203p\202te jamais.",
     "Une suite de 0 et de 1 sans hasard : toujours la m\204me, jamais p\203riodique.",
     {"LECTURE", "METAL", "BASE"}, TV_MORSE, -1, 0, 20, 3, 0, 0},
};
/* niveau de chaque preset de timbre, Q8 (mesuré par faire.sh essais) */
static const uint16_t TOX_GAIN[448] = {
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
    136, 547, 223, 171, 578, 391, 604, 526, 196, 172, 468, 368, 337, 429, 229, 180,
};
/* la police : avance, puis 11 rangées, la ligne de base sous la 8e (bit 1 = 1re colonne) ; codes 32 .. 126 puis les accents (Ç à ç è é ê ô) */
#define TOX_FN 102u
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
    {5, 0, 0, 0, 12, 18, 2, 18, 12, 8, 4, 0},   /* Ç */
    {4, 0, 2, 4, 0, 12, 10, 10, 12, 0, 0, 0},   /* à */
    {4, 0, 0, 0, 0, 12, 2, 2, 12, 4, 2, 0},   /* ç */
    {4, 0, 2, 4, 0, 4, 14, 2, 12, 0, 0, 0},   /* è */
    {4, 0, 8, 4, 0, 4, 14, 2, 12, 0, 0, 0},   /* é */
    {4, 0, 4, 10, 0, 4, 14, 2, 12, 0, 0, 0},   /* ê */
    {4, 0, 4, 10, 0, 4, 10, 10, 4, 0, 0, 0},   /* ô */
};
