#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""La liste FINALE des algos (choix du 2026-12-23), dans l'ordre du potard ALGO, avec leurs textes d'écran et leurs presets.
Sert à la maquette jouable et servira de modèle au firmware.

    python3 proto/maquette/liste.py presets.h [gains.json]
    python3 proto/maquette/liste.py --interface firmware/src/tox_list.h build/proto/maquette/gains.json

Un algo : clé (ALGS[] de firmware/src/algos/algos.c ; NAT_* = ondes d'origine du moteur), nom d'écran (8 caractères au plus), famille, phrase du pop-up, texte de
l'accueil, réglages A B C (8 caractères au plus), dessin, presets.
Un preset propre : (nom, (A, B, C), enveloppe, chaîne, balayage, transposition, boucle, réverbération)
  enveloppe : 0 bref, 1 tenu, 2 lent, 3 lourd, 4 frappé      chaîne : "" = l'algo nu, sinon un preset TOXIC (filtre, drive, MOD...)
  balayage : None ou (potard, valeur) : aller-retour lent    boucle (PLAY) : 0 riff 1 coups 2 tenu 3 drone 4 mélodie 10 nappe 11 basse 12 percu
"""
import json
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
R, S, H, D, M, N, B, C = 0, 1, 2, 3, 4, 10, 11, 12
BREF, TENU, LENT, LOURD, FRAPPE = range(5)
WAVES = ["SAW", "SQR", "FM", "NOISE", "MASK"]

# presets communs : (nom, enveloppe, chaîne, boucle, réverbération) ; A B C = ceux du 1er preset propre de l'algo
COMMON = [("NU", BREF, "", R, 15), ("NAPPE", LENT, "", N, 80), ("ACID", -1, "ACID HI", R, 15), ("CRI", -1, "SHRIEK", S, 25),
          ("RING", -1, "RING", R, 20), ("LASER", -1, "LASER", S, 30), ("SIRENE", -1, "SIREN", H, 30), ("CRUSH", -1, "CRUSH", R, 15)]
SLOW = ("NU", "ACID", "CRI", "LASER", "CRUSH")   # sans intérêt sur un son qui met des secondes à bouger
HIT = ("NAPPE", "SIRENE")                        # un son frappé ne tient pas

T = []


def t(key, name, fam, phrase, text, pots, view, own, without=()):
    T.append(dict(key=key, name=name, type="TIMBRE", fam=fam, phrase=phrase, text=text, pots=pots, view=view, own=own, without=without))


# ---------------------------------------------------------------- 1. les classiques (moteur TOXIC, 193 presets déjà validés)
t("NAT_ACID", "ACID", "CLASSIQUE", "Une scie ou un carré dans un filtre qui couine.",
  "Le son TB-303 : la résonance poussée dans la saturation. Tes cris et tes acids sont ici.", ["CUTOFF", "RESO", "DRIVE"], "filter", [])
t("NAT_FM", "FM", "CLASSIQUE", "Une onde en fait vibrer une autre : du métal.",
  "Deux sinus. Le rapport choisit la cloche ou la tôle, l'indice choisit l'éclat.", ["RATIO", "INDEX", "RING"], "fm", [])
t("NAT_MASK", "BITMASK", "CLASSIQUE", "Un sinus coupé en 16 tranches, chacune modifiée.",
  "32 masques dessinent l'onde tranche par tranche. SCAN les fait défiler à l'attaque.", ["MASK", "SCAN", "SOUFFLE"], "slices", [])
t("NAT_NOISE", "NOISE", "CLASSIQUE", "Du bruit blanc sculpté par le filtre.",
  "Vent, vapeur, pluie : pas de note, seulement une couleur.", ["CUTOFF", "RESO", "DRIVE"], "filter", [])
# ---------------------------------------------------------------- 2. numérique et sale
t("LOGIC", "LOGIC", "NUMERIQUE", "Deux ondes mélangées bit à bit : XOR, AND, OR.",
  "Du métal sale de vieille console. L'opération change tout, le rapport accorde ou casse.", ["RAPPORT", "OPERAT.", "BITS"], "bits",
  [("4 OPS", (45, 0, 127), TENU, "", (1, 127), 0, H, 25), ("TOLE", (71, 0, 127), FRAPPE, "", None, 0, S, 25),
   ("CONSOLE", (32, 43, 60), BREF, "", None, 0, R, 10), ("RADIO", (99, 110, 127), TENU, "", (0, 60), 12, N, 45),
   ("LOGICRI", (58, 100, 127), -1, "SHRIEK", (0, 110), 12, R, 20)])
t("WALSH", "WALSH", "NUMERIQUE", "Une somme d'ondes carrées à deux valeurs.",
  "Creux, rêche, primitif. NUMERO balaie comme un filtre par crans.", ["NUMERO", "LARGEUR", "DANSE"], "steps",
  [("CRANS", (0, 20, 0), TENU, "", (0, 127), 0, H, 20), ("ORGUE 8B", (40, 70, 60), TENU, "", None, 0, M, 45),
   ("CREUX", (18, 10, 0), BREF, "", None, 0, R, 25), ("GRAVE 8B", (30, 60, 20), LOURD, "", (1, 120), -12, B, 15),
   ("PICOTE", (110, 15, 90), BREF, "", None, 12, S, 40), ("FOULE", (70, 127, 127), LENT, "", (0, 20), 0, N, 80)], ("ACID", "CRUSH"))
t("BYTE", "BYTEBEAT", "NUMERIQUE", "Une formule de calcul jouée comme un son.",
  "8 formules : chacune est déjà un petit morceau fractal. La note règle la vitesse.", ["FORMULE", "DECAL 1", "DECAL 2"], "bits",
  [("FRACTAL", (0, 40, 40), TENU, "", (1, 100), 0, H, 15), ("MORCEAU", (36, 60, 60), TENU, "", None, 24, D, 20),
   ("GLITCH", (85, 30, 80), BREF, "", None, 12, R, 10), ("BYTECRI", (55, 30, 60), -1, "SHRIEK", None, 12, R, 15)])
t("FBAM", "FBAM", "NUMERIQUE", "Une onde dont le volume se module lui-même.",
  "D'abord rond et chaud, puis ça déraille. RETARD creuse le son.", ["BOUCLE", "RETARD", "HETERO"], "wave",
  [("DERAILLE", (0, 0, 0), TENU, "", (0, 127), 0, H, 20), ("CREUSE", (95, 0, 0), TENU, "", (1, 127), 0, H, 30),
   ("CHAUDE", (60, 0, 0), LOURD, "", None, -12, B, 10), ("ROBOT", (90, 40, 127), BREF, "", None, 0, R, 20)], ("RING",))
t("FEEDFM", "FEEDFM", "NUMERIQUE", "Une FM qui se module avec sa propre sortie.",
  "Peu : une scie. Trop : un bruit qui garde la note. Le chaos arrive vers 90.", ["RETRO", "RAPPORT", "INDICE"], "wave",
  [("CHAOS", (0, 32, 60), TENU, "", (0, 127), 0, N, 30), ("BRUITEE", (85, 71, 90), FRAPPE, "", None, 0, C, 35),
   ("DECHIRE", (125, 50, 115), FRAPPE, "", (1, 100), -12, C, 25), ("SCIE FM", (62, 32, 20), LOURD, "", None, -12, B, 10)])
# ---------------------------------------------------------------- 3. FM et brillant
t("MODFM", "MODFM", "BRILLANT", "Une FM lisse : les harmoniques montent ensemble.",
  "Pas de creux ni de retournement : INDICE s'ouvre comme un filtre.", ["RAPPORT", "INDICE", "DESACC."], "wave",
  [("OUVERTE", (30, 0, 0), TENU, "", (1, 127), 0, H, 30), ("CLOCHE", (50, 60, 60), FRAPPE, "", None, 12, M, 55),
   ("VERRE FM", (110, 90, 30), BREF, "", None, 0, R, 35)])
t("DSF", "DSF", "BRILLANT", "Une infinité d'harmoniques en une seule formule.",
  "Très droit, très brillant. Hors des nombres entiers, le son devient cloche.", ["RAPPORT", "BRILLANT", "BATTEM."], "partials",
  [("RAYON", (24, 0, 0), TENU, "", (1, 127), 0, H, 25), ("DURE", (83, 90, 20), FRAPPE, "", None, 0, S, 45),
   ("AIGUILLE", (59, 120, 0), BREF, "", None, 12, R, 20)])
t("VPS", "VPS", "BRILLANT", "Un cosinus dont on tord la lecture.",
  "Les timbres Casio CZ avec un axe de plus : un balayage résonant sans filtre.", ["PLI", "HAUTEUR", "NET"], "bend",
  [("TORDU", (64, 5, 0), TENU, "", (1, 127), 0, H, 20), ("NET", (64, 5, 127), TENU, "", (1, 127), 0, H, 30),
   ("BASSE CZ", (100, 12, 0), LOURD, "", (0, 5), -12, B, 15), ("VPSACID", (15, 60, 0), -1, "ACID HI", (1, 110), 12, R, 15)])
t("FOLD", "FOLD", "BRILLANT", "Une onde dont les sommets se replient.",
  "L'inverse d'un filtre : on part d'un son pur et on ajoute des plis. Lourd dans le grave.", ["PLIS", "SYMETRIE", "DURETE"], "wave",
  [("PLIEE", (20, 20, 0), LOURD, "", (0, 115), -12, B, 20), ("POINTUE", (70, 70, 120), LOURD, "", None, -12, B, 20),
   ("OMBRE", (60, 0, 30), LENT, "", (1, 127), 0, N, 70), ("GRINCE", (110, 40, 60), BREF, "", None, 12, R, 20)])
t("TERRAIN", "TERRAIN", "BRILLANT", "Un point tourne sur un relief : l'altitude sonne.",
  "Plus l'orbite est large, plus il passe de collines. DERIVE le fait voyager.", ["RAYON", "ORBITE", "DERIVE"], "terrain",
  [("ORBITE", (5, 10, 0), TENU, "", (0, 110), 0, H, 25), ("VOYAGE", (75, 30, 70), TENU, "", None, 12, D, 40),
   ("CRETES", (100, 90, 40), FRAPPE, "", None, 0, S, 35), ("VALLEE", (45, 60, 45), LENT, "", (1, 10), 0, N, 80)])
t("ADDITIVE", "ADDITIF", "BRILLANT", "16 sinus empilés, qui dérivent peu à peu.",
  "Orgue, puis cloche, puis gong quand DERIVE monte. Les aigus meurent d'abord.", ["DERIVE", "BRILLANT", "EXTINCT."], "partials",
  [("BOURDON", (0, 100, 0), LENT, "", (0, 90), 0, N, 70), ("GLAS", (62, 105, 40), LOURD, "", None, 12, B, 90),
   ("GONG", (120, 115, 14), LENT, "", None, 0, N, 100)])
# ---------------------------------------------------------------- 4. voix
t("VOSIM", "VOSIM", "VOIX", "Des petites bosses, puis du silence : un nez.",
  "Voix de robot nasale. FORMANT reste en place quand la note change.", ["FORMANT", "BOSSES", "CHUTE"], "wave",
  [("ROBOT", (10, 40, 60), TENU, "", (0, 120), -12, H, 20), ("NASAL", (72, 60, 50), TENU, "", None, -12, M, 30),
   ("CANARD", (95, 25, 70), BREF, "", None, 0, R, 15), ("VOXCRI", (100, 40, 40), -1, "SHRIEK", (0, 60), 0, R, 20)])
t("CROISEE", "CROISEE", "VOIX", "Une voix invisible sculpte du vent ou du feu.",
  "8 filtres copient la bouche d'une voix sur une matière brute. Troublant.", ["VOYELLE", "NETTETE", "MATIERE"], "bands",
  [("VENT", (0, 110, 0), LENT, "", (0, 127), 0, N, 80), ("HABITE", (20, 105, 64), LENT, "", (0, 110), 0, N, 80),
   ("BRASIER", (64, 95, 127), LENT, "", (0, 10), 0, N, 70), ("SOUFFLE", (90, 120, 20), BREF, "", None, 0, R, 40)])
# ---------------------------------------------------------------- 5. vivant et chaotique
t("GENDYN", "GENDYN", "CHAOTIQUE", "L'onde se redessine au hasard à chaque tour.",
  "L'idée de Xenakis. PAS bas : une note qui respire. PAS haut : un insecte électrique.", ["PAS", "DERIVE", "POINTS"], "points",
  [("RESPIRE", (25, 6, 90), TENU, "", (0, 90), 0, H, 30), ("ESSAIM", (70, 40, 127), TENU, "", (1, 127), 12, H, 30),
   ("INSECTE", (120, 60, 40), BREF, "", None, 24, S, 30), ("GENACID", (75, 20, 90), -1, "ACID HI", None, 12, R, 15)])
t("RUNGLER", "RUNGLER", "CHAOTIQUE", "Deux ondes se bousculent via 8 bits de mémoire.",
  "Une touche suffit : la séquence de bips se fait seule et se répète presque.", ["HORLOGE", "CHAOS", "COMPAR."], "register",
  [("BIPS", (18, 60, 60), TENU, "", None, 12, H, 30), ("HORLOGE", (10, 45, 127), TENU, "", (0, 127), 0, H, 20),
   ("ALARME", (30, 90, 127), TENU, "", (1, 30), 12, D, 35), ("COUPCRI", (50, 80, 127), -1, "SHRIEK", (1, 20), 0, S, 20)])
t("PULSAR", "PULSAR", "CHAOTIQUE", "Des grains espacés : du battement au drone.",
  "Lent, c'est un rythme. Vers 20 grains par seconde, il se fond en note.", ["TRAINS", "CYCLES", "TROUS"], "long",
  [("FUSION", (4, 45, 0), LENT, "", (0, 110), 12, N, 50), ("NERFS", (72, 30, 40), LENT, "", (2, 100), 24, N, 60),
   ("CLICS", (62, 60, 70), TENU, "", None, 24, H, 45)])
# ---------------------------------------------------------------- 6. métal et percussion
t("BANDED", "BANDES", "METAL", "Verre, barre ou bol : frappé ou frotté.",
  "Un écho accordé pour chaque mode de la matière. ARCHET fait chanter le bol.", ["MATIERE", "TENUE", "ARCHET"], "modes",
  [("BARRE", (0, 120, 0), FRAPPE, "", None, 0, M, 40), ("BOL", (80, 124, 0), FRAPPE, "", None, 0, M, 70),
   ("FROTTE", (80, 122, 60), LENT, "", (2, 110), 0, N, 70), ("ALIEN", (127, 120, 0), FRAPPE, "", None, 0, S, 50)], HIT)
t("KARPLUS", "KARPLUS", "METAL", "Une corde de bruit qui tourne en rond.",
  "CASSE la transforme en caisse claire. MUTATION la fait glitcher.", ["CASSE", "TENUE", "MUTATION"], "string",
  [("CORDE", (0, 124, 0), FRAPPE, "", None, 0, M, 40), ("CASSEE", (0, 118, 0), BREF, "", (0, 127), 0, R, 20),
   ("GLITCHEE", (0, 126, 100), FRAPPE, "", None, 0, M, 30), ("CAISSE", (127, 90, 0), BREF, "", None, -12, S, 25)], HIT)
t("MESH", "MESH", "METAL", "Une vraie petite peau de 64 points.",
  "TENSION fait s'envoler la note à la frappe. Une seule voix à la fois.", ["TENUE", "TENSION", "ENDROIT"], "skin",
  [("PEAU", (90, 0, 0), FRAPPE, "", (2, 127), -12, C, 20), ("GONG 2D", (118, 110, 90), FRAPPE, "", None, -12, M, 60),
   ("TENDUE", (60, 60, 60), FRAPPE, "", None, 12, C, 25)], HIT + ("SIRENE", "LASER"))
t("PHISEM", "PHISEM", "METAL", "Des grains qui s'entrechoquent dans une coque.",
  "Maracas, gravier, gouttes de verre. Secoué à la croche.", ["DENSITE", "COQUE", "RESO"], "grains",
  [("MARACAS", (110, 30, 20), TENU, "", None, 0, H, 15), ("GOUTTES", (45, 50, 122), TENU, "", (1, 110), 0, H, 60),
   ("GRAVIER", (127, 90, 60), BREF, "", None, 0, S, 20)], ("SIRENE", "LASER", "NAPPE"))
# ---------------------------------------------------------------- 7. nappes
t("SUBHARM", "SUBHARM", "NAPPE", "La note divisée par 2, 3, 4 : un accord dessous.",
  "Le principe du Trautonium : un accord mineur lourd sous une seule touche.", ["VOIX", "SCIE", "MOUVEM."], "divs",
  [("DESSOUS", (100, 40, 0), LENT, "", None, 24, N, 60), ("MOBILE", (127, 80, 90), LENT, "", None, 24, N, 70),
   ("TRAUTON", (45, 110, 0), LOURD, "", None, 12, B, 30)], ("LASER", "CRUSH"))
t("LORENZ", "LORENZ", "NAPPE", "Un papillon chaotique pilote toute la nappe.",
  "X ouvre le filtre, Y mélange 5 scies, Z agrandit la salle. Ça ne boucle jamais.", ["VITESSE", "PROFOND.", "DESACC."], "butterfly",
  [("RESPIRE", (45, 100, 50), LENT, "", None, 0, N, 90), ("INSTABLE", (105, 127, 100), LENT, "", None, 12, N, 70),
   ("ABIME", (22, 120, 30), LENT, "", None, -12, N, 100)], SLOW)
t("LENIA", "LENIA", "NAPPE", "Des créatures floues règlent 8 harmoniques.",
  "Un jeu de la vie sans tout ou rien. Leurs passages sous les capteurs font le son.", ["ESPECE", "VITESSE", "ETIRE"], "cells",
  [("ABYSSE", (40, 100, 0), LENT, "", None, 0, N, 90), ("VIVANT", (90, 125, 60), LENT, "", None, 12, N, 70),
   ("GLAUQUE", (120, 80, 127), LENT, "", None, 0, N, 100)], SLOW)

# ---------------------------------------------------------------- 8. à l'écoute (faire.sh nouveaux) : pas encore dans le firmware
NOUVEAUX = ("LARSEN", "SYRINX", "RESSORT", "HEXA", "SPIRALE", "SYNC", "POKEY")
if os.environ.get("ALG_ESSAIS"):
    t("LARSEN", "LARSEN", "METAL", "Un micro trop près de son enceinte.",
      "Le sifflement s'accroche, sature, et saute d'une harmonique à l'autre quand MICRO bouge.", ["HARMON.", "GAIN", "MICRO"], "wave",
      [("ACCROCHE", (40, 20, 0), TENU, "", (0, 110), 0, H, 30), ("STRIDENT", (105, 70, 0), BREF, "", None, 0, R, 20),
       ("MICRO", (60, 60, 100), TENU, "", None, 0, D, 35), ("HURLEUR", (30, 127, 40), BREF, "", (0, 90), 12, S, 30)], ("CRI",))
    t("SYRINX", "SYRINX", "VOIX", "La gorge d'un oiseau : souffler et tendre.",
      "GESTE dessine la syllabe : elle monte, fait une bosse, ou descend. VITESSE la répète.", ["GESTE", "VITESSE", "RAUQUE"], "wave",
      [("MERLE", (40, 70, 0), TENU, "", (0, 100), 24, H, 40), ("CRIQUET", (90, 125, 20), BREF, "", None, 24, S, 30),
       ("CORBEAU", (100, 50, 120), TENU, "", None, 0, H, 30), ("JUNGLE", (20, 85, 45), TENU, "", (0, 127), 24, M, 60)], ("NAPPE",))
    t("RESSORT", "RESSORT", "METAL", "Un ressort qu'on frappe : piou.",
      "Les aigus sortent avant les graves. ETIRE replie le son en plusieurs pious.", ["DISPERS.", "TENUE", "ETIRE"], "wave",
      [("PIOU", (120, 60, 0), FRAPPE, "", None, 0, S, 30), ("SLINKY", (80, 122, 40), FRAPPE, "", None, 0, M, 45),
       ("PISTOLET", (127, 20, 100), BREF, "", None, -12, R, 20), ("RAIL", (45, 126, 127), FRAPPE, "", (0, 90), 12, S, 50)], HIT)
    t("HEXA", "HEXA", "METAL", "La tôle de la TR-808 : six ondes désaccordées.",
      "Le principe de sa cymbale. A 64 : les vrais écarts. FER la rend plus dure.", ["ECART", "COULEUR", "FER"], "wave",
      [("CYMBALE", (64, 90, 0), FRAPPE, "", None, 0, S, 25), ("CHARLEY", (64, 127, 30), BREF, "", None, 12, R, 10),
       ("CLOCHE", (64, 20, 0), FRAPPE, "", None, 0, M, 30), ("BLINDAGE", (100, 70, 127), TENU, "", (0, 30), 0, H, 30)])
    t("SPIRALE", "SPIRALE", "NAPPE", "Une montée qui ne finit jamais.",
      "Au milieu, elle s'arrête. À gauche, elle descend. INTERV. resserre les voix.", ["VITESSE", "BRILLANT", "INTERV."], "wave",
      [("MONTEE", (95, 100, 0), LENT, "", None, 12, N, 50), ("CHUTE", (35, 110, 0), LENT, "", None, 12, N, 60),
       ("SIRENES", (115, 110, 60), TENU, "", None, 12, D, 40), ("VERTIGE", (80, 90, 110), LENT, "", (0, 30), 12, N, 80)], ("ACID",))
    t("SYNC", "SYNC", "BRILLANT", "Une onde forcée de redémarrer par une autre.",
      "TENSION déchire le son sans changer la note. ROND l'adoucit, ECART l'épaissit.", ["TENSION", "ROND", "ECART"], "wave",
      [("DECHIRE", (10, 0, 0), TENU, "", (0, 120), 0, H, 20), ("LEAD", (55, 0, 40), BREF, "", (0, 100), 12, R, 20),
       ("FLUTE", (40, 127, 0), TENU, "", (0, 110), 0, H, 35), ("SYNCACID", (70, 0, 20), -1, "ACID HI", (0, 20), 0, R, 15)])
    t("POKEY", "POKEY", "NUMERIQUE", "Le bruit métallique des consoles Atari.",
      "Un faux hasard très court qui devient une note. Chaque DIVISEUR a son timbre.", ["SUITE", "DIVISEUR", "DEFILE"], "bits",
      [("PUCE", (5, 25, 0), BREF, "", None, 0, R, 10), ("BEGAIE", (30, 0, 90), TENU, "", None, 0, H, 15),
       ("MOTEUR", (50, 40, 30), LOURD, "", None, 0, B, 15), ("TOLE", (75, 60, 0), FRAPPE, "", None, 12, S, 30)])

# ---------------------------------------------------------------- compositions
# preset : (nom, (A, B, C), timbre, nom du preset de ce timbre)
K = []


def k(key, kind, name, fam, phrase, text, pots, view, own):
    K.append(dict(key=key, kind=kind, name=name, type="COMPO", fam=fam, phrase=phrase, text=text, pots=pots, view=view, own=own))


k("MARKOV", 1, "MARKOV", "MELODIE", "Il apprend un riff et le continue à sa façon.",
  "LIBERTE basse : ton riff, à peine dévié. Haute : les mêmes notes sans la phrase.", ["MODELE", "LIBERTE", "SILENCES"], "markov",
  [("HYPNO", (64, 40, 0), "GENDYN", "ESSAIM"), ("DEVIE", (0, 45, 0), "VOSIM", "CANARD"), ("MENTAL", (32, 50, 0), "LOGIC", "TOLE")])
k("PLANTES", 2, "PLANTES", "MELODIE", "Une phrase qui pousse comme une plante.",
  "Une règle remplace chaque note par plusieurs. La même figure en petit et en grand.", ["PLANTE", "ANGLE", "POUSSE"], "lsys",
  [("FLOCON", (32, 10, 60), "KARPLUS", "GLITCHEE"), ("ALGUE", (0, 30, 100), "LOGIC", "CONSOLE"), ("DRAGON", (64, 10, 127), "FBAM", "ROBOT"),
   ("BUISSON", (96, 50, 60), "BANDED", "ALIEN")])
k("MARCHE", 3, "MARCHE", "MELODIE", "Une mélodie sombre qui rampe vers le grave.",
  "Elle ne va qu'à la note voisine. ATTRACT. l'empêche de s'échapper.", ["MODE", "ATTRACT.", "LENTEUR"], "walk",
  [("RAMPE", (96, 7, 36), "NAT_MASK", "RING"), ("ORIENT", (0, 60, 60), "CROISEE", "SOUFFLE"), ("LOCRIEN", (32, 90, 80), "WALSH", "ORGUE 8B"),
   ("HARMO", (64, 50, 70), "SUBHARM", "TRAUTON")])
k("NUEE", 4, "NUEE", "MELODIE", "6 oiseaux : leur vol donne note et panoramique.",
  "Ils se suivent sans se cogner. Les bips passent de gauche à droite.", ["COHESION", "SEPARE", "VITESSE"], "birds",
  [("BIPS VOL", (60, 50, 60), "LOGIC", "TOLE"), ("GOUTTES", (30, 80, 25), "PHISEM", "GOUTTES"), ("CRISTAUX", (90, 40, 45), "MODFM", "VERRE FM")])
k("CELLULES", 5, "CELLULES", "RYTHME", "Une boucle de 16 pas qui se réécrit seule.",
  "Chaque case vivante joue. Elles naissent et meurent selon leurs voisines.", ["REGLE", "EVOLUT.", "GRAINES"], "grid",
  [("MUTANT", (32, 80, 90), "RUNGLER", "BIPS"), ("BOUCLE", (0, 30, 40), "GENDYN", "GENACID"), ("SIERPIN", (64, 80, 5), "WALSH", "CREUX")])
k("EUCLIDE", 6, "EUCLIDE", "RYTHME", "Trois cercles de longueurs différentes.",
  "Ils glissent l'un sur l'autre et se retrouvent après 22 secondes, ou 5 minutes.", ["LONGUEUR", "DENSITE", "DECALAGE"], "circles",
  [("13 8 16", (0, 64, 0), "LOGIC", "TOLE"), ("4 MIN", (64, 64, 60), "BANDED", "ALIEN"), ("DENSE", (96, 110, 90), "FEEDFM", "BRUITEE")])
k("MORSE", 7, "MORSE", "RYTHME", "Un groove cassé qui ne se répète jamais.",
  "Une suite de 0 et de 1 sans hasard : toujours la même, jamais périodique.", ["LECTURE", "METAL", "BASE"], "morse",
  [("TERNAIRE", (107, 122, 105), "RUNGLER", "COUPCRI"), ("CASSE", (0, 64, 0), "LOGIC", "TOLE"), ("NERVEUX", (32, 70, 0), "BYTE", "GLITCH")])

NAT = {"NAT_ACID": (1, ("SAW", "SQR"), (0, 0, 0), 0), "NAT_FM": (2, ("FM",), (51, 78, 0), 2), "NAT_NOISE": (3, ("NOISE",), (0, 0, 0), 3),
       "NAT_MASK": (4, ("MASK",), (68, 30, 0), 4)}


def toxic():
    """les 193 presets de eng_sfx.c : (nom, onde)"""
    src = open(os.path.join(ROOT, "firmware/src/eng_sfx.c"), encoding="utf-8").read()
    names = re.findall(r'^    \{"([^"]+)", \{[^}]*\}, \{', src, re.M)
    waves = re.findall(r"SFX_PATCH(?:_DL)?\(SFX_(\w+),", src[src.index("SFX_PATCHES[] = {"):])
    assert len(names) == len(waves) == 193, (len(names), len(waves))
    return list(zip(names, waves))


def algc():
    src = open(os.path.join(ROOT, "firmware/src/algos/algos.c"), encoding="utf-8").read()
    return re.findall(r'^    \{"(\w+)",', src[src.index("static const alg_t ALGS[]"):], re.M)


def build():
    """les presets de timbre à plat (lignes C) et, par algo, [(nom, commun, n° de ligne)]"""
    tox, algs, rows = toxic(), algc(), []
    idx = {n: i for i, (n, _) in enumerate(tox)}
    for a in T:
        a["list"] = []

        def add(name, common, **r):
            assert len(name) <= 8, name
            a["list"].append([name, common, len(rows)])
            rows.append(dict(dict(alg=-1, nat=0, wave=-1, pidx=-1, p=(0, 0, 0), env=-1, sw=-1, to=0, tr=0, loop=0, rev=15), **r))
        assert len(a["name"]) <= 8 and all(len(x) <= 8 for x in a["pots"]), a["name"]
        if a["key"] in NAT:
            nat, waves, p, wv = NAT[a["key"]]
            loop = {1: R, 2: M, 3: H, 4: M}[nat]
            for i, (n, w) in enumerate(tox):
                if w in waves:
                    add(n, 0, nat=nat, pidx=i, loop=loop, rev=20)
            if nat in (2, 4):
                for n, e, ch, lp, rv in COMMON[2:7]:
                    add(n, 1, nat=nat, wave=wv, pidx=idx[ch], p=p, loop=lp, rev=rv)
            continue
        alg = algs.index(a["key"])
        for n, p, e, ch, sw, tr, lp, rv in a["own"]:
            add(n, 0, alg=alg, pidx=idx[ch] if ch else -1, p=p, env=e, sw=sw[0] if sw else -1, to=sw[1] if sw else 0, tr=tr, loop=lp, rev=rv)
        first = a["own"][0]
        # potards des communs : ceux du 1er preset, à mi-course du balayage
        p = [round((v + first[4][1]) / 2) if first[4] and i == first[4][0] else v for i, v in enumerate(first[1])]
        for n, e, ch, lp, rv in COMMON:
            if n not in a["without"]:
                add(n, 1, alg=alg, pidx=idx[ch] if ch else -1, p=p, env=e, loop=lp, rev=rv, tr=0)
    for c in K:
        assert len(c["name"]) <= 8 and all(len(x) <= 8 for x in c["pots"]), c["name"]
        c["list"] = []
        for n, p, tk, tn in c["own"]:
            assert len(n) <= 8, n
            a = next(x for x in T if x["key"] == tk)
            c["list"].append([n, 0, next(r[2] for r in a["list"] if r[0] == tn), list(p), T.index(a)])
    return rows


ENVS = [(0, 42, 60, 22), (8, 60, 127, 45), (60, 60, 127, 90), (3, 70, 110, 45), (0, 74, 40, 60)]   # M_ENVS de machine.c


def firmware(path):
    """firmware/src/algos/alg_presets.h : un preset par algo, au nom de l'algo (son 1er preset propre sans chaîne)"""
    out = ("/* SPDX-License-Identifier: GPL-3.0-only\n * Copyright (C) 2026 Julien Salies */\n"
           "/* Écrit par : python3 proto/maquette/liste.py --firmware %s. Un preset nu par algo, pour l'entendre avec\n"
           " * l'interface de Felucca. Inclus deux fois par eng_sfx.c. Ajout à la fin seulement : le rang est sauvegardé.\n"
           " *         nom, n° dans ALGS[], A, B, C, ATK, DEC, SUS, REL, PITCH, balayage (1..3 = A..C), jusqu'où, REVERB */\n" % path)
    algs = algc()
    for a in sorted((a for a in T if a["key"] not in NAT), key=lambda a: algs.index(a["key"])):
        n, p, e, ch, sw, tr, lp, rv = next(x for x in a["own"] if not x[3])
        pitch = 64 + (tr * 63 + 23) // 24 if tr > 0 else 64 - (-tr * 63 + 23) // 24     # m_pitch_byte de machine.c
        v = [algs.index(a["key"]), *p, *ENVS[e], pitch, sw[0] + 1 if sw else 0, sw[1] if sw else 0, rv]
        out += 'ALG_PRESET("%s", %s)   /* %s */\n' % (a["name"], ", ".join(map(str, v)), n)
    open(path, "w", encoding="utf-8").write(out)


VIEWS = ["wave", "slices", "steps", "bits", "long", "points", "partials", "terrain", "bend", "bands", "register", "modes", "string", "skin",
         "grains", "divs", "butterfly", "cells", "markov", "lsys", "walk", "birds", "grid", "circles", "morse", "filter", "fm"]


def interface(path, gains):
    """firmware/src/tox_list.h : textes, presets et police de l'interface du firmware (tox_ui.c, tox_play.c). Les presets communs et les 193
    presets TOXIC n'y sont pas répétés : le firmware les retrouve par la même règle que build() (vérifié par tests/toxui_test.c)."""
    tox, algs, rows = toxic(), algc(), build()
    g = json.load(open(gains, encoding="utf-8"))
    font = json.load(open(os.path.join(ROOT, "proto/maquette/tiny5.json"), encoding="utf-8"))
    idx = {n: i for i, (n, _) in enumerate(tox)}
    used = {c for a in T + K for x in (a["name"], a["fam"], a["phrase"], a["text"], *a["pots"]) for c in x}
    extra = sorted(c for c in used if ord(c) > 126)     # les accents : un octet chacun, à partir de 127
    code = {c: 127 + i for i, c in enumerate(extra)}

    def q(s):
        return '"' + "".join("\\%03o" % code[c] if c in code else {'"': '\\"', "\\": "\\\\"}.get(c, c) for c in s) + '"'
    out = ("/* SPDX-License-Identifier: GPL-3.0-only\n * Copyright (C) 2026 Julien Salies */\n"
           "/* Écrit par : python3 proto/maquette/liste.py --interface %s build/proto/maquette/gains.json. Ne pas modifier :\n"
           " * les textes et les presets se changent dans liste.py. Police : Tiny5 (Stefan Schmidt, OFL 1.1). */\n" % path)
    out += "enum { " + ", ".join("TV_" + v.upper() for v in VIEWS) + " };\n"
    out += "enum { TOX_NT = %d, TOX_NK = %d };\n" % (len(T), len(K))
    out += "/* preset propre : nom, A B C, enveloppe (-1 : celle de la chaîne), chaîne (preset TOXIC, -1 : l'algo nu), balayage (0..2, -1), jusqu'où,\n"
    out += " * PITCH, boucle, REVERB */\nstatic const tox_own_t TOX_OWN[] = {\n"
    firsts, n = [], 0
    for a in T:
        firsts.append(n)
        for nm, p, e, ch, sw, tr, lp, rv in a["own"]:
            out += "    {%s, {%d, %d, %d}, %d, %d, %d, %d, %d, %d, %d},\n" % (
                q(nm), *p, e, idx[ch] if ch else -1, sw[0] if sw else -1, sw[1] if sw else 0, tr, lp, rv)
            n += 1
    out += "};\n/* presets communs : nom, enveloppe, chaîne, boucle, REVERB */\nstatic const tox_common_t TOX_COMMON[] = {\n"
    for nm, e, ch, lp, rv in COMMON:
        out += "    {%s, %d, %d, %d, %d},\n" % (q(nm), e, idx[ch] if ch else -1, lp, rv)
    out += "};\n/* preset de composition : nom, A B C, timbre, preset de ce timbre */\nstatic const tox_cown_t TOX_COWN[] = {\n"
    cfirst, n = [], 0
    for c in K:
        cfirst.append(n)
        for nm, _, row, p, ti in c["list"]:
            tp = next(i for i, x in enumerate(T[ti]["list"]) if x[2] == row)
            out += "    {%s, {%d, %d, %d}, %d, %d},\n" % (q(nm), *p, ti, tp)
            n += 1
    out += ("};\n/* nom, famille, phrase, texte, 3 potards, dessin, algo (-1 : onde d'origine), onde d'origine (1 ACID 2 FM 3 NOISE 4 BITMASK),\n"
            " * 1er preset propre, combien, presets communs (bit k), 1er gain */\nstatic const tox_algo_t TOX_ALGOS[TOX_NT + TOX_NK] = {\n")
    for i, a in enumerate(T):
        nat = NAT[a["key"]][0] if a["key"] in NAT else 0
        com = 0 if nat in (1, 3) else 0x7C if nat else sum(1 << j for j, c in enumerate(COMMON) if c[0] not in a["without"])
        out += "    {%s, %s,\n     %s,\n     %s,\n     {%s}, TV_%s, %d, %d, %d, %d, 0x%02X, %d},\n" % (
            q(a["name"]), q(a["fam"]), q(a["phrase"]), q(a["text"]), ", ".join(map(q, a["pots"])), a["view"].upper(),
            -1 if nat else algs.index(a["key"]), nat, firsts[i], len(a["own"]), com, a["list"][0][2])
    for i, c in enumerate(K):
        out += "    {%s, %s,\n     %s,\n     %s,\n     {%s}, TV_%s, -1, 0, %d, %d, 0, 0},\n" % (
            q(c["name"]), q(c["fam"]), q(c["phrase"]), q(c["text"]), ", ".join(map(q, c["pots"])), c["view"].upper(), cfirst[i], len(c["own"]))
    out += "};\n/* niveau de chaque preset de timbre, Q8 (mesuré par faire.sh essais) */\nstatic const uint16_t TOX_GAIN[%d] = {" % len(rows)
    out += "".join(("\n    " if i % 24 == 0 else " ") + "%d," % g.get(str(i), 256) for i in range(len(rows)))
    out += "\n};\n/* la police : avance, puis 11 rangées, la ligne de base sous la 8e (bit 1 = 1re colonne) ; codes 32 .. 126 puis les accents (%s) */\n" % " ".join(extra)
    out += "#define TOX_FN %du\nstatic const uint8_t TOX_FONT[TOX_FN][12] = {\n" % (95 + len(extra))
    for c in [chr(x) for x in range(32, 127)] + extra:
        z = font.get(c) or font["?"]
        assert len(z) == 14 and not z[1] and not z[13], (c, z)
        out += "    {%s},   /* %s */\n" % (", ".join(map(str, [z[0]] + z[2:13])), c if c not in "*/\\" else "")
    open(path, "w", encoding="utf-8").write(out + "};\n")


def main():
    if sys.argv[1] == "--firmware":
        return firmware(sys.argv[2])
    if sys.argv[1] == "--interface":
        return interface(sys.argv[2], sys.argv[3])
    rows, g = build(), {}
    if len(sys.argv) > 2 and os.path.exists(sys.argv[2]):
        g = json.load(open(sys.argv[2], encoding="utf-8"))
    out = "/* écrit par proto/maquette/liste.py : ne pas modifier */\nstatic const preset2_t PRESETS[] = {\n"
    for i, r in enumerate(rows):
        out += "    {%d, %d, %d, %d, {%d, %d, %d}, %d, %d, %d, %d, %d, %d, %d},\n" % (
            r["alg"], r["nat"], r["wave"], r["pidx"], *r["p"], r["env"], r["sw"], r["to"], r["tr"], r["loop"], r["rev"], g.get(str(i), 256))
    open(sys.argv[1], "w", encoding="utf-8").write(out + "};\n")
    print("%d timbres, %d compositions, %d presets de timbre (dont %d communs)" % (
        len(T), len(K), len(rows), sum(x[1] for a in T for x in a["list"])))


if __name__ == "__main__":
    main()
