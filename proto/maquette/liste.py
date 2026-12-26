#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""La liste FINALE des algos (choix du 2026-12-23, revu le 2026-12-26), avec leurs textes d'écran et leurs presets.
Sert à la maquette jouable et servira de modèle au firmware.

    python3 proto/maquette/liste.py presets.h [gains.json]
    python3 proto/maquette/liste.py --interface firmware/src/tox_list.h build/proto/maquette/gains.json

T est l'ordre ENREGISTRÉ (autosave) : ajout à la fin seulement. ORDRE est celui du potard ALGORITHM, par famille : il se change librement.

Un algo : clé (ALGS[] de firmware/src/algos/algos.c ; NAT_* = ondes d'origine du moteur), nom d'écran (8 caractères au plus), phrase du pop-up, texte de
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


def t(key, name, phrase, text, pots, view, own, without=()):
    T.append(dict(key=key, name=name, phrase=phrase, text=text, pots=pots, view=view, own=own, without=without))


# ---------------------------------------------------------------- 1. les classiques (moteur TOXIC, 193 presets déjà validés)
t("NAT_ACID", "ACID", "Le couinement acid de la TB-303.",
  "Un son gras qui couine. CUTOFF l'ouvre, RESO le fait siffler, DRIVE le salit.", ["CUTOFF", "RESO", "DRIVE"], "acid", [])
t("NAT_FM", "FM", "Du métal : cloche, tôle ou barre.",
  "RATIO choisit l'objet, de la note juste à la tôle. INDEX le rend plus brillant.", ["RATIO", "INDEX", "RING"], "fm", [])
t("NAT_MASK", "BITMASK", "Une onde douce découpée en tranches.",
  "MASK choisit le découpage, du doux au haché. SCAN le fait défiler à chaque note.", ["MASK", "SCAN", "SOUFFLE"], "mask", [])
t("NAT_NOISE", "NOISE", "Du souffle : vent, vapeur ou pluie.",
  "Pas de note. CUTOFF va du sourd à l'aigu, RESO fait siffler, DRIVE salit.", ["CUTOFF", "RESO", "DRIVE"], "noise", [])
# ---------------------------------------------------------------- 2. numérique et sale
t("LOGIC", "LOGIC", "Du métal sale de vieille console.",
  "Deux sons mélangés par calcul. OPERAT. change le calcul, RAPPORT accorde ou casse.", ["RAPPORT", "OPERAT.", "BITS"], "logic",
  [("4 OPS", (45, 0, 127), TENU, "", (1, 127), 0, H, 25), ("TOLE", (71, 0, 127), FRAPPE, "", None, 0, S, 25),
   ("CONSOLE", (32, 43, 60), BREF, "", None, 0, R, 10), ("RADIO", (99, 110, 127), TENU, "", (0, 60), 12, N, 45),
   ("LOGICRI", (58, 100, 127), -1, "SHRIEK", (0, 110), 12, R, 20)])
t("WALSH", "WALSH", "Un son creux et rêche de jeu vidéo.",
  "Entre l'orgue et la console. NUMERO change le timbre par crans, DANSE le fait bouger.", ["NUMERO", "LARGEUR", "DANSE"], "walsh",
  [("CRANS", (0, 20, 0), TENU, "", (0, 127), 0, H, 20), ("ORGUE 8B", (40, 70, 60), TENU, "", None, 0, M, 45),
   ("CREUX", (18, 10, 0), BREF, "", None, 0, R, 25), ("GRAVE 8B", (30, 60, 20), LOURD, "", (1, 120), -12, B, 15),
   ("PICOTE", (110, 15, 90), BREF, "", None, 12, S, 40), ("FOULE", (70, 127, 127), LENT, "", (0, 20), 0, N, 80)], ("ACID", "CRUSH"))
t("BYTE", "BYTEBEAT", "Un calcul qui joue un morceau tout seul.",
  "FORMULE choisit parmi 8 boucles étranges. DECAL1 et DECAL2 changent leur motif.", ["FORMULE", "DECAL1", "DECAL2"], "byte",
  [("FRACTAL", (0, 40, 40), TENU, "", (1, 100), 0, H, 15), ("MORCEAU", (36, 60, 60), TENU, "", None, 24, D, 20),
   ("GLITCH", (85, 30, 80), BREF, "", None, 12, R, 10), ("BYTECRI", (55, 30, 60), -1, "SHRIEK", None, 12, R, 15)])
t("FBAM", "FBAM", "Un son chaud qui finit par dérailler.",
  "BOUCLE pousse le son : chaud au début, cassé à la fin. RETARD le creuse.", ["BOUCLE", "RETARD", "HETERO"], "fbam",
  [("DERAILLE", (0, 0, 0), TENU, "", (0, 127), 0, H, 20), ("CREUSE", (95, 0, 0), TENU, "", (1, 127), 0, H, 30),
   ("CHAUDE", (60, 0, 0), LOURD, "", None, -12, B, 10), ("ROBOT", (90, 40, 127), BREF, "", None, 0, R, 20)], ("RING",))
t("FEEDFM", "FEEDFM", "Un son qui s'emballe jusqu'au bruit.",
  "RETRO va de la scie au chaos : ça bascule vers 90. Le bruit garde la note jouée.", ["RETRO", "RAPPORT", "INDICE"], "feedfm",
  [("CHAOS", (0, 32, 60), TENU, "", (0, 127), 0, N, 30), ("BRUITEE", (85, 71, 90), FRAPPE, "", None, 0, C, 35),
   ("DECHIRE", (125, 50, 115), FRAPPE, "", (1, 100), -12, C, 25), ("SCIE FM", (62, 32, 20), LOURD, "", None, -12, B, 10)])
# ---------------------------------------------------------------- 3. FM et brillant
t("MODFM", "MODFM", "Une FM douce, qui s'ouvre comme un filtre.",
  "INDICE fait monter les aigus en douceur. DESACC. transforme le son en cloche.", ["RAPPORT", "INDICE", "DESACC."], "modfm",
  [("OUVERTE", (30, 0, 0), TENU, "", (1, 127), 0, H, 30), ("CLOCHE", (50, 60, 60), FRAPPE, "", None, 12, M, 55),
   ("VERRE FM", (110, 90, 30), BREF, "", None, 0, R, 35)])
t("DSF", "DSF", "Un son dur et brillant, droit comme un rayon.",
  "BRILLE ajoute des aigus. RAPPORT passe d'un son juste à une cloche dure.", ["RAPPORT", "BRILLE", "BATT."], "dsf",
  [("RAYON", (24, 0, 0), TENU, "", (1, 127), 0, H, 25), ("DURE", (83, 90, 20), FRAPPE, "", None, 0, S, 45),
   ("AIGUILLE", (59, 120, 0), BREF, "", None, 12, R, 20)])
t("VPS", "VPS", "Un balayage net, façon Casio CZ.",
  "On dirait un filtre qui s'ouvre. HAUTEUR fait le balayage, NET nettoie le son.", ["PLI", "HAUTEUR", "NET"], "vps",
  [("TORDU", (64, 5, 0), TENU, "", (1, 127), 0, H, 20), ("NET", (64, 5, 127), TENU, "", (1, 127), 0, H, 30),
   ("BASSE CZ", (100, 12, 0), LOURD, "", (0, 5), -12, B, 15), ("VPSACID", (15, 60, 0), -1, "ACID HI", (1, 110), 12, R, 15)])
t("FOLD", "FOLD", "Un son rond qu'on plie pour le salir.",
  "Lourd dans le grave, sale dans l'aigu. PLIS ajoute du mordant, DURETE le rend pointu.", ["PLIS", "SYMETRIE", "DURETE"], "fold",
  [("PLIEE", (20, 20, 0), LOURD, "", (0, 115), -12, B, 20), ("POINTUE", (70, 70, 120), LOURD, "", None, -12, B, 20),
   ("OMBRE", (60, 0, 30), LENT, "", (1, 127), 0, N, 70), ("GRINCE", (110, 40, 60), BREF, "", None, 12, R, 20)])
t("TERRAIN", "TERRAIN", "Un son qui voyage et change tout seul.",
  "Un point tourne sur des collines. RAYON enrichit le son, DERIVE le fait voyager.", ["RAYON", "ORBITE", "DERIVE"], "terrain",
  [("ORBITE", (5, 10, 0), TENU, "", (0, 110), 0, H, 25), ("VOYAGE", (75, 30, 70), TENU, "", None, 12, D, 40),
   ("CRETES", (100, 90, 40), FRAPPE, "", None, 0, S, 35), ("VALLEE", (45, 60, 45), LENT, "", (1, 10), 0, N, 80)])
t("ADDITIVE", "ADDITIF", "Un orgue qui devient cloche, puis gong.",
  "DERIVE va de l'orgue au gong. BRILLE ajoute des aigus, EXTINCT. les fait mourir.", ["DERIVE", "BRILLE", "EXTINCT."], "additive",
  [("BOURDON", (0, 100, 0), LENT, "", (0, 90), 0, N, 70), ("GLAS", (62, 105, 40), LOURD, "", None, 12, B, 90),
   ("GONG", (120, 115, 14), LENT, "", None, 0, N, 100)])
# ---------------------------------------------------------------- 4. voix
t("VOSIM", "VOSIM", "Une voix de robot au nez bouché.",
  "FORMANT change la voyelle, du grave à l'aigu. Elle reste la même sur toutes les notes.", ["FORMANT", "BOSSES", "CHUTE"], "vosim",
  [("ROBOT", (10, 40, 60), TENU, "", (0, 120), -12, H, 20), ("NASAL", (72, 60, 50), TENU, "", None, -12, M, 30),
   ("CANARD", (95, 25, 70), BREF, "", None, 0, R, 15), ("VOXCRI", (100, 40, 40), -1, "SHRIEK", (0, 60), 0, R, 20)])
t("CROISEE", "CROISEE", "Du vent ou du feu qui semble parler.",
  "VOYELLE forme la bouche : ou, o, a, é, i. MATIERE va du vent au métal, puis au feu.", ["VOYELLE", "NET", "MATIERE"], "croisee",
  [("VENT", (0, 110, 0), LENT, "", (0, 127), 0, N, 80), ("HABITE", (20, 105, 64), LENT, "", (0, 110), 0, N, 80),
   ("BRASIER", (64, 95, 127), LENT, "", (0, 10), 0, N, 70), ("SOUFFLE", (90, 120, 20), BREF, "", None, 0, R, 40)])
# ---------------------------------------------------------------- 5. vivant et chaotique
t("GENDYN", "GENDYN", "Un son redessiné au hasard sans arrêt.",
  "PAS bas : une note qui respire. PAS haut : un insecte. DERIVE la fait jouer faux.", ["PAS", "DERIVE", "POINTS"], "gendyn",
  [("RESPIRE", (25, 6, 90), TENU, "", (0, 90), 0, H, 30), ("ESSAIM", (70, 40, 127), TENU, "", (1, 127), 12, H, 30),
   ("INSECTE", (120, 60, 40), BREF, "", None, 24, S, 30), ("GENACID", (75, 20, 90), -1, "ACID HI", None, 12, R, 15)])
t("RUNGLER", "RUNGLER", "Une machine qui improvise des bips.",
  "Tiens une touche : ça joue tout seul. HORLOGE règle la vitesse, CHAOS écarte les notes.", ["HORLOGE", "CHAOS", "COMP."], "rungler",
  [("BIPS", (18, 60, 60), TENU, "", None, 12, H, 30), ("HORLOGE", (10, 45, 127), TENU, "", (0, 127), 0, H, 20),
   ("ALARME", (30, 90, 127), TENU, "", (1, 30), 12, D, 35), ("COUPCRI", (50, 80, 127), -1, "SHRIEK", (1, 20), 0, S, 20)])
t("PULSAR", "PULSAR", "Des clics qui accélèrent jusqu'à faire une note.",
  "TRAINS lent : un rythme. TRAINS rapide : une note. TROUS enlève des clics au hasard.", ["TRAINS", "CYCLES", "TROUS"], "pulsar",
  [("FUSION", (4, 45, 0), LENT, "", (0, 110), 12, N, 50), ("NERFS", (72, 30, 40), LENT, "", (2, 100), 24, N, 60),
   ("CLICS", (62, 60, 70), TENU, "", None, 24, H, 45)])
# ---------------------------------------------------------------- 6. métal et percussion
t("BANDED", "BANDES", "Une barre, un verre ou un bol qu'on frappe.",
  "MATIERE choisit l'objet, TENUE sa durée. ARCHET le frotte au lieu de le frapper.", ["MATIERE", "TENUE", "ARCHET"], "bandes",
  [("BARRE", (0, 120, 0), FRAPPE, "", None, 0, M, 40), ("BOL", (80, 124, 0), FRAPPE, "", None, 0, M, 70),
   ("FROTTE", (80, 122, 60), LENT, "", (2, 110), 0, N, 70), ("ALIEN", (127, 120, 0), FRAPPE, "", None, 0, S, 50)], HIT)
t("KARPLUS", "KARPLUS", "Une corde pincée, qu'on peut casser.",
  "CASSE change la corde en caisse claire. MUTATION la fait glitcher, TENUE la prolonge.", ["CASSE", "TENUE", "MUTATION"], "karplus",
  [("CORDE", (0, 124, 0), FRAPPE, "", None, 0, M, 40), ("CASSEE", (0, 118, 0), BREF, "", (0, 127), 0, R, 20),
   ("GLITCHEE", (0, 126, 100), FRAPPE, "", None, 0, M, 30), ("CAISSE", (127, 90, 0), BREF, "", None, -12, S, 25)], HIT)
t("MESH", "MESH", "Une peau de tambour, du tom au gong.",
  "TENSION fait grimper la note à la frappe. ENDROIT : centre ou bord. Une note à la fois.", ["TENUE", "TENSION", "ENDROIT"], "mesh",
  [("PEAU", (90, 0, 0), FRAPPE, "", (2, 127), -12, C, 20), ("GONG 2D", (118, 110, 90), FRAPPE, "", None, -12, M, 60),
   ("TENDUE", (60, 60, 60), FRAPPE, "", None, 12, C, 25)], HIT + ("SIRENE", "LASER"))
t("PHISEM", "PHISEM", "Des maracas, du gravier ou des gouttes.",
  "Des grains secoués dans une boîte. DENSITE en met plus, RESO les change en gouttes.", ["DENSITE", "COQUE", "RESO"], "phisem",
  [("MARACAS", (110, 30, 20), TENU, "", None, 0, H, 15), ("GOUTTES", (45, 50, 122), TENU, "", (1, 110), 0, H, 60),
   ("GRAVIER", (127, 90, 60), BREF, "", None, 0, S, 20)], ("SIRENE", "LASER", "NAPPE"))
# ---------------------------------------------------------------- 7. nappes
t("SUBHARM", "SUBHARM", "Un accord grave et sombre sous une seule touche.",
  "VOIX ajoute des notes de plus en plus graves. MOUVEM. les fait changer une à une.", ["VOIX", "SCIE", "MOUVEM."], "subharm",
  [("DESSOUS", (100, 40, 0), LENT, "", None, 24, N, 60), ("MOBILE", (127, 80, 90), LENT, "", None, 24, N, 70),
   ("TRAUTON", (45, 110, 0), LOURD, "", None, 12, B, 30)], ("LASER", "CRUSH"))
t("LORENZ", "LORENZ", "Une nappe qui respire sans jamais se répéter.",
  "Un point chaotique pilote la nappe. VITESSE le presse, PROF. amplifie ses effets.", ["VITESSE", "PROF.", "DESACC."], "lorenz",
  [("RESPIRE", (45, 100, 50), LENT, "", None, 0, N, 90), ("INSTABLE", (105, 127, 100), LENT, "", None, 12, N, 70),
   ("ABIME", (22, 120, 30), LENT, "", None, -12, N, 100)], SLOW)
t("LENIA", "LENIA", "Des créatures vivantes qui jouent la nappe.",
  "Des microbes bougent, et leurs passages font le son. ESPECE et VITESSE les changent.", ["ESPECE", "VITESSE", "ETIRE"], "lenia",
  [("ABYSSE", (40, 100, 0), LENT, "", None, 0, N, 90), ("VIVANT", (90, 125, 60), LENT, "", None, 12, N, 70),
   ("GLAUQUE", (120, 80, 127), LENT, "", None, 0, N, 100)], SLOW)

# ---------------------------------------------------------------- 8. ajoutés le 2026-12-26
# Un nouvel algo se met TOUJOURS À LA FIN : l'autosave du FM-1 retient sa place dans cette liste (trk[1].preset). Au milieu, une session
# enregistrée avant l'ajout se rallumerait avec un autre algo.
t("LARSEN", "LARSEN", "Un micro trop près de son enceinte.",
  "Un sifflement strident. HARMON. règle sa hauteur, GAIN sa force, MICRO le fait sauter.", ["HARMON.", "GAIN", "MICRO"], "larsen",
  [("ACCROCHE", (40, 20, 0), TENU, "", (0, 110), 0, H, 30), ("STRIDENT", (105, 70, 0), BREF, "", None, 0, R, 20),
   ("MICRO", (60, 60, 100), TENU, "", None, 0, D, 35), ("HURLEUR", (30, 127, 40), BREF, "", (0, 90), 12, S, 30)], ("CRI",))
t("SYRINX", "SYRINX", "Un oiseau, un insecte ou un corbeau.",
  "GESTE dessine le cri : il monte ou descend. VITESSE le répète, RAUQUE l'enroue.", ["GESTE", "VITESSE", "RAUQUE"], "syrinx",
  [("MERLE", (40, 70, 0), TENU, "", (0, 100), 24, H, 40), ("CRIQUET", (90, 125, 20), BREF, "", None, 24, S, 30),
   ("CORBEAU", (100, 50, 120), TENU, "", None, 0, H, 30), ("JUNGLE", (20, 85, 45), TENU, "", (0, 127), 24, M, 60)], ("NAPPE",))
t("RESSORT", "RESSORT", "Un ressort qu'on frappe : piou, comme un laser.",
  "DISPERS. va du clic au long piou. ETIRE en fait plusieurs, TENUE les répète.", ["DISPERS.", "TENUE", "ETIRE"], "ressort",
  [("PIOU", (120, 60, 0), FRAPPE, "", None, 0, S, 30), ("SLINKY", (80, 122, 40), FRAPPE, "", None, 0, M, 45),
   ("PISTOLET", (127, 20, 100), BREF, "", None, -12, R, 20), ("RAIL", (45, 126, 127), FRAPPE, "", (0, 90), 12, S, 50)], HIT)
t("HEXA", "HEXA", "La cymbale métallique de la TR-808.",
  "ECART à 64 : la vraie 808. COULEUR va vers l'aigu, FER rend le son plus dur.", ["ECART", "COULEUR", "FER"], "hexa",
  [("CYMBALE", (64, 90, 0), FRAPPE, "", None, 0, S, 25), ("CHARLEY", (64, 127, 30), BREF, "", None, 12, R, 10),
   ("CLOCHE", (64, 20, 0), FRAPPE, "", None, 0, M, 30), ("BLINDAGE", (100, 70, 127), TENU, "", (0, 30), 0, H, 30)])
t("SPIRALE", "SPIRALE", "Une montée qui ne finit jamais.",
  "VITESSE : à droite ça monte, à gauche ça descend, au milieu ça s'arrête.", ["VITESSE", "BRILLE", "INTERV."], "spirale",
  [("MONTEE", (95, 100, 0), LENT, "", None, 12, N, 50), ("CHUTE", (35, 110, 0), LENT, "", None, 12, N, 60),
   ("SIRENES", (115, 110, 60), TENU, "", None, 12, D, 40), ("VERTIGE", (80, 90, 110), LENT, "", (0, 30), 12, N, 80)], ("ACID",))
t("SYNC", "SYNC", "Un lead qui hurle et se déchire.",
  "TENSION fait hurler le son sans changer la note. ROND l'adoucit, ECART l'épaissit.", ["TENSION", "ROND", "ECART"], "sync",
  [("DECHIRE", (10, 0, 0), TENU, "", (0, 120), 0, H, 20), ("LEAD", (55, 0, 40), BREF, "", (0, 100), 12, R, 20),
   ("FLUTE", (40, 127, 0), TENU, "", (0, 110), 0, H, 35), ("SYNCACID", (70, 0, 20), -1, "ACID HI", (0, 20), 0, R, 15)])
t("POKEY", "POKEY", "Le bruit métallique des consoles Atari.",
  "Un grésillement qui joue des notes. DIVISEUR change le timbre, DEFILE le fait bégayer.", ["SUITE", "DIVISEUR", "DEFILE"], "pokey",
  [("PUCE", (5, 25, 0), BREF, "", None, 0, R, 10), ("BEGAIE", (30, 0, 90), TENU, "", None, 0, H, 15),
   ("MOTEUR", (50, 40, 30), LOURD, "", None, 0, B, 15), ("TOLE", (75, 60, 0), FRAPPE, "", None, 12, S, 30)])

# ---------------------------------------------------------------- l'ordre du potard, et la famille affichée
# Du plus musical au plus bruitage (2026-12-26) : ce qui joue une mélodie, ce qui tient longtemps, ce qui se frappe et résonne, les effets
# (machines, puis strident, vivant, vent). Déplacer un nom suffit ; aucune session enregistrée n'en dépend.
ORDRE = [("LEAD", "ACID SYNC VPS DSF MODFM FOLD FBAM WALSH BITMASK VOSIM"),
         ("NAPPE", "ADDITIF TERRAIN SUBHARM LORENZ LENIA CROISEE SPIRALE"),
         ("METAL", "FM BANDES KARPLUS RESSORT MESH HEXA PHISEM"),
         ("FX", "LOGIC POKEY BYTEBEAT RUNGLER PULSAR FEEDFM LARSEN GENDYN SYRINX NOISE")]
RANGS = [next(i for i, a in enumerate(T) if a["name"] == n) for _, names in ORDRE for n in names.split()]     # rang du potard -> place dans T
assert sorted(RANGS) == list(range(len(T))), "ORDRE : chaque algo une fois"
for fam, names in ORDRE:
    for n in names.split():
        a = next(a for a in T if a["name"] == n)
        a["fam"], a["num"] = fam, RANGS.index(T.index(a)) + 1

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
    """les presets à plat (lignes C) et, par algo, [(nom, commun, n° de ligne)]"""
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


# les scènes de firmware/src/tox_anim.c (AN_SCENES), une par algo, dans le même ordre
VIEWS = [a["view"] for a in T]


def interface(path, gains):
    """firmware/src/tox_list.h : textes, presets et police de l'interface du firmware (tox_ui.c). Les presets communs et les 193
    presets TOXIC n'y sont pas répétés : le firmware les retrouve par la même règle que build() (vérifié par tests/toxui_test.c)."""
    tox, algs, rows = toxic(), algc(), build()
    g = json.load(open(gains, encoding="utf-8"))
    font = json.load(open(os.path.join(ROOT, "proto/maquette/tiny5.json"), encoding="utf-8"))
    idx = {n: i for i, (n, _) in enumerate(tox)}
    used = {c for a in T for x in (a["name"], a["fam"], a["phrase"], a["text"], *a["pots"]) for c in x}
    extra = sorted(c for c in used if ord(c) > 126)     # les accents : un octet chacun, à partir de 127
    code = {c: 127 + i for i, c in enumerate(extra)}

    def q(s):
        return '"' + "".join("\\%03o" % code[c] if c in code else {'"': '\\"', "\\": "\\\\"}.get(c, c) for c in s) + '"'
    out = ("/* SPDX-License-Identifier: GPL-3.0-only\n * Copyright (C) 2026 Julien Salies */\n"
           "/* Écrit par : python3 proto/maquette/liste.py --interface %s build/proto/maquette/gains.json. Ne pas modifier :\n"
           " * les textes et les presets se changent dans liste.py. Police : Tiny5 (Stefan Schmidt, OFL 1.1). */\n" % path)
    out += "enum { " + ", ".join("TV_" + v.upper() for v in VIEWS) + " };\n"
    out += "enum { TOX_N = %d };\n" % len(T)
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
    out += ("};\n/* nom, famille, phrase, texte, 3 potards, dessin, algo (-1 : onde d'origine), onde d'origine (1 ACID 2 FM 3 NOISE 4 BITMASK),\n"
            " * 1er preset propre, combien, presets communs (bit k), 1er gain */\nstatic const tox_algo_t TOX_ALGOS[TOX_N] = {\n")
    for i, a in enumerate(T):
        nat = NAT[a["key"]][0] if a["key"] in NAT else 0
        com = 0 if nat in (1, 3) else 0x7C if nat else sum(1 << j for j, c in enumerate(COMMON) if c[0] not in a["without"])
        out += "    {%s, %s,\n     %s,\n     %s,\n     {%s}, TV_%s, %d, %d, %d, %d, 0x%02X, %d},\n" % (
            q(a["name"]), q(a["fam"]), q(a["phrase"]), q(a["text"]), ", ".join(map(q, a["pots"])), a["view"].upper(),
            -1 if nat else algs.index(a["key"]), nat, firsts[i], len(a["own"]), com, a["list"][0][2])
    out += "};\n/* l'ordre du potard ALGORITHM : rang -> place dans TOX_ALGOS (la place, elle, est enregistrée) */\n"
    out += "static const uint8_t TOX_ORDER[TOX_N] = {%s};\n" % ", ".join(map(str, RANGS))
    out += "/* niveau de chaque preset, Q8 (mesuré par faire.sh essais) */\nstatic const uint16_t TOX_GAIN[%d] = {" % len(rows)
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
    print("%d algos, %d presets (dont %d communs)" % (
        len(T), len(rows), sum(x[1] for a in T for x in a["list"])))


if __name__ == "__main__":
    main()
