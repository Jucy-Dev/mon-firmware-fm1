#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""La liste FINALE des algos (choix du 2026-12-23), dans l'ordre du potard ALGO, avec leurs textes d'écran et leurs presets.
Sert à la maquette jouable et servira de modèle au firmware.

    python3 proto/maquette/liste.py presets.h [gains.json]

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
  "Le son TB-303 : la résonance poussée dans la saturation. Tes cris et tes acids sont ici.", ["CUTOFF", "RESO", "DRIVE"], "wave", [])
t("NAT_FM", "FM", "CLASSIQUE", "Une onde en fait vibrer une autre : du métal.",
  "Deux sinus. Le rapport choisit la cloche ou la tôle, l'indice choisit l'éclat.", ["RATIO", "INDEX", "RING"], "wave", [])
t("NAT_MASK", "BITMASK", "CLASSIQUE", "Un sinus coupé en 16 tranches, chacune modifiée.",
  "32 masques dessinent l'onde tranche par tranche. SCAN les fait défiler à l'attaque.", ["MASK", "SCAN", "SOUFFLE"], "slices", [])
t("NAT_NOISE", "NOISE", "CLASSIQUE", "Du bruit blanc sculpté par le filtre.",
  "Vent, vapeur, pluie : pas de note, seulement une couleur.", ["CUTOFF", "RESO", "DRIVE"], "wave", [])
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


def main():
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
