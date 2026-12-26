#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""La fiche de chaque algo : année, auteur, explication pour non-spécialiste, sources (3 au plus), et le preset de la page d'écoute.

C'est LA référence pour l'année, l'auteur et les sources : `python3 proto/maquette/fiches.py` les recopie dans l'en-tête des fichiers
firmware/src/algos/*.c. Une source sans adresse est la publication d'origine, citée sans avoir été relue.
"""
import os
import re
import textwrap

W = "https://en.wikipedia.org/wiki/"
JOS = "https://ccrma.stanford.edu/~jos/"
F = {}


def f(key, fichier, an, auteur, texte, sources, son):
    assert 1 <= len(sources) <= 3, key
    F[key] = dict(fichier=fichier, an=an, auteur=auteur, texte=texte, sources=sources, son=son)


# ---------------------------------------------------------------- classiques
f("NAT_ACID", "alg_acid", "1981", "Tadao Kikumoto (Roland), pour la TB-303",
  "Une onde très riche, scie ou carré, passe dans un filtre qui coupe les aigus. Ce filtre a une forte résonance : il siffle à l'endroit où il coupe. À chaque note il s'ouvre d'un coup puis se referme, et c'est ce mouvement qui fait « ouin ». Une saturation écrase ensuite le sifflement, ce qui donne le côté baveux de l'acid. Avec un filtre qui ne garde qu'une bande étroite, le même principe fait les cris.",
  [("Roland TB-303", W + "Roland_TB-303"), ("V. Välimäki, A. Huovilainen, « Antialiasing Oscillators in Subtractive Synthesis », IEEE Signal Processing Magazine, 2007", None)], "ACID HI")
f("NAT_FM", "alg_fm", "1967, publiée en 1973", "John Chowning (Stanford)",
  "On prend un son pur et on fait vibrer sa hauteur, mais si vite que l'oreille n'entend plus un vibrato : elle entend un nouveau timbre. RATIO est le rapport entre les deux vitesses : un nombre entier donne un son musical, un nombre à virgule donne une cloche ou une tôle. INDEX règle la force de la vibration, donc la brillance. C'est le principe du DX7 et du FM-1 d'usine.",
  [("Frequency modulation synthesis", W + "Frequency_modulation_synthesis"), ("J. O. Smith, Spectral Audio Signal Processing", JOS + "sasp/"), ("J. Chowning, « The Synthesis of Complex Audio Spectra by Means of Frequency Modulation », JAES 21, 1973", None)], "METAL")
f("NAT_MASK", "alg_bitmask", "2022", "Kodamo (synthétiseur MASK1) pour l'idée ; calcul et masques : maison",
  "On coupe une onde pure en 16 tranches. Un masque dit quoi faire de chacune : la garder, la retourner, la couper, la répéter ou la doubler. Chaque coupure ajoute des harmoniques, et 32 masques vont du plus doux au plus haché. Le masque peut avancer pendant la note, en fondu : le timbre se transforme sans à-coups. Kodamo ne publie pas son calcul, celui-ci est le nôtre.",
  [("Kodamo Mask 1, MusicRadar", "https://www.musicradar.com/news/kodamo-mask-1-synth"), ("J. O. Smith, Introduction to Digital Filters", JOS + "filters/")], "SCAN")
f("NAT_NOISE", "alg_noise", "2003", "George Marsaglia, pour le générateur de hasard",
  "Le bruit blanc est une suite de nombres tirés au hasard, 44 100 fois par seconde : toutes les fréquences à la fois, sans note. Seul le filtre lui donne un caractère, comme une main devant une bouche qui souffle : vent, vapeur, sifflement. L'ordinateur n'ayant pas de vrai hasard, une petite recette de décalages de bits en fabrique une imitation, très rapide.",
  [("G. Marsaglia, « Xorshift RNGs », Journal of Statistical Software, 2003", "https://www.jstatsoft.org/article/view/v008i14")], "STEAM")
# ---------------------------------------------------------------- numérique
f("LOGIC", "alg_logic", "années 1980", "pas d'auteur unique ; assemblage maison",
  "Dans une machine, un son est une suite de nombres écrits en 0 et en 1. Ici, on prend deux ondes pures et on compare leurs chiffres un par un. XOR garde ce qui est différent, AND ce qui est commun, OR tout ce qui est allumé. Le résultat n'a plus rien de naturel : du métal sale, comme une vieille console. La quatrième opération, la plus violente, est à nous.",
  [("V.-M. Heikkilä, musique et opérations bit à bit, 2011", "https://arxiv.org/abs/1112.1368"), ("J. O. Smith, Introduction to Digital Filters", JOS + "filters/")], "4 OPS")
f("WALSH", "alg_walsh", "1923, en musique dès 1973", "Joseph L. Walsh (les fonctions) ; Bernard Hutchins (la synthèse)",
  "On sait fabriquer n'importe quel son en additionnant des ondes rondes. Walsh a montré qu'on peut faire pareil avec des ondes carrées, qui ne valent que +1 ou -1. Ici on en mélange une poignée, choisie par NUMERO : le résultat est un escalier de 16 marches. Le son est creux et rêche, entre l'orgue et le jeu vidéo.",
  [("B. Hutchins, « Experimental Electronic Music Devices Employing Walsh Functions », JAES 21, 1973", "https://www.aes.org/e-lib/browse.cfm?elib=1940"), ("J. D. Tillman, Exploring Walsh Functions", "https://till.com/articles/walsh/")], "ORGUE 8B")
f("BYTE", "alg_byte", "2011", "Ville-Matias Heikkilä, dit viznut",
  "Un compteur avance : 1, 2, 3, 4... On met ce nombre dans une petite formule, et le résultat est envoyé tel quel au haut-parleur. Rien d'autre. Certaines formules produisent pourtant un rythme, une mélodie et un timbre en même temps, avec des motifs qui se répètent en petit et en grand. La note jouée règle la vitesse du compteur. 8 formules au choix, chacune avec deux réglages.",
  [("V.-M. Heikkilä, « Discovering novel computer music techniques by exploring the space of short computer programs »", "https://arxiv.org/abs/1112.1368")], "MORCEAU")
f("FBAM", "alg_fbam", "2011", "Jari Kleimola, Victor Lazzarini, Vesa Välimäki, Joseph Timoney",
  "Le volume d'une onde pure est commandé par sa propre sortie, un instant plus tôt : elle se pousse elle-même. Au début, l'onde se penche et devient chaude, presque une scie. Si on augmente BOUCLE, elle s'emballe, et une saturation l'empêche d'exploser : c'est là que ça déraille. RETARD éloigne la reprise dans le temps et creuse le son.",
  [("J. Kleimola et al., « Feedback Amplitude Modulation Synthesis », 2011 (PDF)", "https://mural.maynoothuniversity.ie/4193/1/VL_feedback.pdf")], "DERAILLE")
f("FEEDFM", "alg_feedfm", "1978, brevet en 1981", "Norio Tomisawa (Yamaha)",
  "C'est une FM dont le premier oscillateur se fait vibrer lui-même. Avec un peu de retour, l'onde ronde devient une scie bien brillante. Avec trop, chaque instant contredit le précédent : le son devient un bruit, mais un bruit qui garde la note. On passe de l'un à l'autre vers 90 sur RETRO. À l'attaque, une poussée rend chaque coup plus sale que la suite.",
  [("N. Tomisawa, brevet US 4 249 447", "https://patents.google.com/patent/US4249447"), ("V. Lazzarini, J. Timoney, « Higher-Order Frequency Modulation Synthesis » (PDF)", "https://arxiv.org/pdf/2305.07909")], "CHAOS")
# ---------------------------------------------------------------- brillant
f("MODFM", "alg_modfm", "2010", "Victor Lazzarini et Joseph Timoney",
  "La FM classique a un défaut : quand on augmente l'intensité, des harmoniques apparaissent puis disparaissent, et le timbre fait des vagues. En remplaçant une partie du calcul par une exponentielle, les harmoniques montent toutes ensemble, sans trou. INDICE s'ouvre alors comme un filtre, régulièrement. C'est une FM douce et prévisible.",
  [("V. Lazzarini, J. Timoney, « Theory and Practice of Modified Frequency Modulation Synthesis », JAES 58, 2010 (PDF)", "https://mural.maynoothuniversity.ie/4697/1/JAES_V58_6_PG459hirez.pdf")], "OUVERTE")
f("DSF", "alg_dsf", "1976", "James A. Moorer (Stanford)",
  "Additionner des dizaines d'harmoniques une par une coûte très cher. Moorer a remarqué que cette longue addition a un raccourci : une seule formule donne le total, même pour une infinité d'harmoniques. BRILLANT dit à quelle vitesse elles faiblissent, RAPPORT à quelle distance elles sont. Avec un écart qui n'est pas un nombre entier, le son devient une cloche dure.",
  [("J. A. Moorer, « The Synthesis of Complex Audio Spectra by Means of Discrete Summation Formulae », 1976", "https://ccrma.stanford.edu/papers/view/2790"), ("G. Scavone, McGill, Discrete Summation Formulae", "https://caml.music.mcgill.ca/~gary/307/week8/node11.html")], "RAYON")
f("VPS", "alg_vps", "2011, d'après Casio en 1984", "Jari Kleimola, Victor Lazzarini, Joseph Timoney, Vesa Välimäki",
  "Au lieu de filtrer un son, on tord la façon de lire une onde pure : on parcourt le début trop vite, la fin trop lentement. C'était l'idée des Casio CZ. VPS laisse placer librement le point où la lecture change de vitesse, en largeur (PLI) et en hauteur. En montant HAUTEUR, on entend un balayage résonant, alors qu'il n'y a aucun filtre.",
  [("J. Kleimola et al., « Vector Phaseshaping Synthesis », DAFx-11 (PDF)", "https://mural.maynoothuniversity.ie/4096/1/vps_dafx11.pdf"), ("Phase distortion synthesis", W + "Phase_distortion_synthesis")], "TORDU")
f("FOLD", "alg_fold", "années 1970", "Don Buchla (module 259)",
  "Pousse une onde trop fort dans un ampli : ses sommets s'écrasent. Ici, ils se replient vers le bas, comme une feuille qu'on plie. Plus on pousse, plus il y a de plis, et chaque pli ajoute des harmoniques. C'est l'inverse d'un filtre : on part d'un son pur et on l'enrichit. Un quart de l'onde de départ reste dessous, pour garder du poids dans les basses.",
  [("F. Esqueda et al., modèles numériques de replieurs, 2017 (PDF)", "https://acris.aalto.fi/ws/portalfiles/portal/16820117/esqueda_et_al_applsci_07_01328_v2_1.pdf"), ("The Buchla Archives, Timbre", "https://www.buchlaarchives.com/blog/timbre-digital-nonlinear-waveshaping")], "PLIEE")
f("TERRAIN", "alg_terrain", "1982", "Yasuhiro Mitsuhashi ; relief maison",
  "Imagine un paysage de collines et un point qui y tourne en rond très vite. Son altitude, à chaque instant, est le son. Un petit cercle reste sur une pente douce : son pur. Un grand cercle traverse plusieurs collines : son riche. DERIVE fait voyager le cercle dans le paysage, et le timbre change tout seul, sans jamais sauter.",
  [("Y. Mitsuhashi, « Audio Signal Synthesis by Functions of Two Variables », JAES 30, 1982", None), ("C. Roads, The Computer Music Tutorial, MIT Press, 1996", None)], "VOYAGE")
f("ADDITIVE", "alg_additive", "années 1960, loi de 1964", "Jean-Claude Risset et Max Mathews (la synthèse) ; Harvey Fletcher (la dérive des partiels)",
  "16 ondes pures sont empilées. Quand elles sont bien rangées (1, 2, 3 fois la note), on entend une seule note d'orgue. Dans une vraie corde de piano ou une barre de métal, celles du haut sont un peu trop hautes : c'est ce que fait DERIVE. Un peu, c'est une cloche ; beaucoup, c'est un gong. EXTINCT. fait mourir les aigus d'abord, comme dans un objet réel.",
  [("H. Fletcher, « Normal Vibration Frequencies of a Stiff Piano String », JASA 36, 1964", "https://physics.byu.edu/docs/publication/1501"), ("Inharmonicity", W + "Inharmonicity"), ("J. O. Smith, Spectral Audio Signal Processing", JOS + "sasp/")], "GLAS")
# ---------------------------------------------------------------- voix
f("VOSIM", "alg_vosim", "1978", "Werner Kaegi et Stan Tempelaars (Utrecht)",
  "Quand on parle, les cordes vocales donnent des coups et la bouche résonne après chacun. VOSIM imite ça très simplement : à chaque période, quelques petites bosses de plus en plus faibles, puis du silence. La largeur des bosses fait la voyelle, et elle ne bouge pas quand la note change, comme une vraie bouche. Le résultat est nasal, un robot qui a le nez bouché.",
  [("W. Kaegi, S. Tempelaars, « VOSIM, A New Sound Synthesis System », JAES 26, 1978", "https://aes2.org/publications/elibrary-page/?id=3271"), ("Csound, opcode vosim", "https://csound.com/manual/opcodes/vosim/")], "ROBOT")
f("CROISEE", "alg_croisee", "1928 à 1939", "Homer Dudley (Bell Labs), le vocodeur ; Miller Puckette pour la voix intérieure (1995)",
  "Une voix est calculée, mais on ne l'entend jamais. 8 filtres mesurent sa forme, instant par instant : quelles zones sont fortes, quelles zones sont faibles. 8 autres filtres imposent cette forme à une matière brute : du vent, du métal qui grince ou du feu. On a l'impression que la matière parle. MATIERE passe de l'une à l'autre.",
  [("Homer Dudley", W + "Homer_Dudley"), ("J. O. Smith, « Dudley's Channel Vocoder »", JOS + "sasp/Dudley_s_Channel_Vocoder.html"), ("M. Puckette, « Formant-Based Audio Synthesis Using Nonlinear Distortion », 1995 (PDF)", "https://musicallyembodiedml.github.io/assets/pdf/paf.pdf")], "HABITE")
# ---------------------------------------------------------------- chaotique
f("GENDYN", "alg_gendyn", "1991", "Iannis Xenakis",
  "L'onde est un dessin fait de quelques points reliés par des droites. À chaque tour, chaque point bouge un peu au hasard, en hauteur et en largeur, sans sortir de ses limites. Le timbre se redessine donc sans cesse. Avec de petits pas, c'est une note qui respire ; avec de grands, un insecte électrique. Xenakis en a tiré une pièce entière, Gendy3.",
  [("Gendy3, IRCAM", "https://brahms.ircam.fr/en/work/gendy3"), ("N. Collins, code de Gendy pour SuperCollider", "https://sources.debian.org/src/supercollider/1%3A3.13.0%2Brepack-3/server/plugins/GendynUGens.cpp"), ("I. Xenakis, Formalized Music, Pendragon, 1992", None)], "RESPIRE")
f("RUNGLER", "alg_rungler", "années 2000, décrit en 2009", "Rob Hordijk (Benjolin, Blippoo Box)",
  "Deux oscillateurs se surveillent. Le second bat la mesure : à chaque coup, il note si le premier est en haut ou en bas, et garde les 8 dernières réponses. Ces réponses changent la hauteur des deux oscillateurs, qui changent les réponses suivantes. La boucle se nourrit d'elle-même : des motifs de bips qui se répètent presque, puis bifurquent. Une seule touche suffit.",
  [("Rob Hordijk Rungler, sdiy.info", "https://sdiy.info/wiki/Rob_Hordijk_Rungler"), ("Rob Hordijk, Synth Anatomy", "https://synthanatomy.com/2022/09/rip-rob-hordijk-dutch-synth-designer-dies-at-64.html"), ("R. Hordijk, « The Blippoo Box », Leonardo Music Journal 19, 2009", None)], "BIPS")
f("PULSAR", "alg_pulsar", "2001", "Curtis Roads",
  "Un petit paquet d'ondes, puis du silence, et on recommence. À 4 paquets par seconde, on entend un rythme. Vers 20, l'oreille n'arrive plus à les séparer : ils fusionnent en une note grave et granuleuse. La note jouée règle l'intérieur du paquet, TRAINS leur cadence. TROUS en supprime au hasard, ce qui rend la nappe nerveuse.",
  [("C. Roads, « Sound Composition with Pulsars », JAES 49, 2001", "https://muse.jhu.edu/article/37574"), ("C. Roads, Microsound, MIT Press, 2001", None)], "FUSION")
# ---------------------------------------------------------------- métal
f("BANDED", "alg_banded", "1999", "Georg Essl et Perry Cook",
  "Un objet qu'on frappe vibre de plusieurs façons à la fois : dans un verre ou un bol, chacune a sa propre note. Ici, chaque vibration est une petite onde qui tourne en rond dans une boucle, avec un filtre qui la garde pure. MATIERE choisit les écarts entre ces notes : barre, verre, bol tibétain, ou un objet impossible. ARCHET frotte au lieu de frapper.",
  [("Banded waveguide synthesis", W + "Banded_waveguide_synthesis"), ("G. Essl, thèse, Princeton, 2002 (PDF)", "https://www.cs.princeton.edu/techreports/2002/659.pdf")], "BOL")
f("KARPLUS", "alg_karplus", "1983", "Kevin Karplus et Alex Strong",
  "On remplit une petite mémoire de bruit et on la relit en boucle : la longueur de la boucle donne la note. À chaque tour, on adoucit un peu le contenu. Le bruit devient alors une corde pincée qui s'éteint. CASSE retourne le signal au hasard : la corde devient une caisse claire. MUTATION, notre ajout, fait sauter la lecture ailleurs dans la boucle.",
  [("Karplus-Strong string synthesis", W + "Karplus%E2%80%93Strong_string_synthesis"), ("J. O. Smith, « The Karplus-Strong Algorithm »", JOS + "pasp/Karplus_Strong_Algorithms.html")], "GLITCHEE")
f("MESH", "alg_mesh", "1993", "Scott Van Duyne et Julius O. Smith (Stanford)",
  "Une vraie petite peau de tambour simulée : 64 points reliés à leurs voisins, comme un filet élastique. On en soulève un, on lâche, et l'onde se promène, rebondit sur les bords et revient. Le son n'est pas dessiné, il est le résultat de la physique. TENSION raidit la peau quand on frappe fort : la note s'envole puis redescend. C'est l'algo le plus lourd : une seule note à la fois.",
  [("S. Van Duyne, J. O. Smith, « Physical Modeling with the 2-D Digital Waveguide Mesh », 1993 (PDF)", JOS + "pdf/mesh.pdf")], "GONG 2D")
f("PHISEM", "alg_phisem", "1997", "Perry Cook (Princeton)",
  "Simuler chaque grain d'une maraca serait bien trop long. Cook a compté les chocs une fois pour toutes, et on les tire maintenant au sort : juste après la secousse il y en a beaucoup, puis de moins en moins. Chaque choc est un minuscule bruit qui fait résonner la coque. COQUE règle sa taille, RESO la fait passer du gravier à la goutte de verre.",
  [("P. Cook, Shakers et PhISEM, Princeton", "https://soundlab.cs.princeton.edu/research/controllers/shakers/"), ("G. Scavone, McGill, PhISEM", "https://caml.music.mcgill.ca/~gary/618/week12/node12.html")], "GOUTTES")
# ---------------------------------------------------------------- nappes
f("SUBHARM", "alg_subharm", "1930", "Friedrich Trautwein, puis Oskar Sala (Trautonium)",
  "D'habitude, un son contient des notes au-dessus de la sienne : 2, 3, 4 fois plus haut. Ici c'est l'inverse : on divise la note par 2, 3, 4, 5, 6. Toutes ces notes graves forment naturellement un accord mineur, soudé à la touche jouée. C'est lourd et tendu : Oskar Sala s'en est servi pour les oiseaux d'Hitchcock. MOUVEM. change les diviseurs un par un.",
  [("Trautonium", W + "Trautonium"), ("The Trautonium Project, Doepfer", "https://doepfer.de/traut/traut_e.htm")], "DESSOUS")
f("LORENZ", "alg_lorenz", "1963", "Edward Lorenz (météorologue, MIT)",
  "Trois équations très simples sur la météo, dont le résultat ne se répète jamais : un point tourne autour d'une aile de papillon, puis passe à l'autre sans prévenir. Ici, il avance lentement et pilote la nappe. Sa position ouvre le filtre, change le mélange entre 5 scies désaccordées et agrandit la salle. La nappe respire et bascule, sans jamais boucler.",
  [("E. Lorenz, « Deterministic Nonperiodic Flow », Journal of the Atmospheric Sciences 20, 1963", None), ("Lorenz system", W + "Lorenz_system")], "RESPIRE")
f("LENIA", "alg_lenia", "2018", "Bert Wang-Chak Chan",
  "Le jeu de la vie, mais sans tout ou rien : chaque case peut être un peu vivante. Elle regarde un anneau de voisines ; s'il y en a juste assez elle grandit, sinon elle s'efface. Des taches molles apparaissent, avancent et se mélangent, comme des microbes. 8 capteurs sont posés sur la grille : quand une créature passe dessous, une harmonique du son monte.",
  [("B. W.-C. Chan, « Lenia, Biology of Artificial Life » (PDF)", "https://arxiv.org/pdf/1812.05433"), ("Lenia", W + "Lenia")], "ABYSSE")
# ---------------------------------------------------------------- compositions
f("MARKOV", "cmp_markov", "1906, en musique en 1957", "Andreï Markov ; Lejaren Hiller et Leonard Isaacson (Illiac Suite)",
  "Il lit un riff et retient ce qui vient d'habitude après chaque petit groupe de notes. Puis il joue : il regarde les dernières notes, et tire au sort une suite parmi celles qu'il a déjà vues. LIBERTE raccourcit sa mémoire : 3 notes, c'est presque une copie ; aucune, il oublie la phrase. Il peut aussi apprendre ce que tu joues au clavier.",
  [("Illiac Suite", W + "Illiac_Suite"), ("J. Fernández, F. Vico, « AI Methods in Algorithmic Composition », 2013 (PDF)", "https://arxiv.org/pdf/1402.0585")], "HYPNO")
f("PLANTES", "cmp_plantes", "1968, en musique en 1986", "Aristid Lindenmayer (biologiste) ; Przemysław Prusinkiewicz",
  "Inventé pour décrire la pousse des plantes. On part d'une lettre, et une règle remplace chaque lettre par plusieurs, encore et encore : la phrase grandit comme une branche. On la lit ensuite comme une partition : une lettre joue une note, + monte, - descend. La même figure revient en petit et en grand. Aucun hasard : le même réglage redonne la même phrase.",
  [("P. Prusinkiewicz, « Score generation with L-systems », 1986", "https://www.algorithmicbotany.org/papers/score.icmc86.html"), ("L-system", W + "L-system")], "FLOCON")
f("MARCHE", "cmp_marche", "1905", "Karl Pearson (la marche aléatoire) ; règles et modes : maison",
  "Un marcheur ivre : à chaque pas, il va à gauche ou à droite, jamais plus loin. Ici, il marche sur les notes d'une gamme sombre, donc la mélodie ne fait jamais de grand saut : elle rampe. Une force le ramène vers la note la plus grave, et une basse tenue la rappelle dessous. Plus ATTRACT. est fort, moins il s'échappe.",
  [("Random walk", W + "Random_walk"), ("C. Ames, « Automated Composition in Retrospect » (PDF)", "https://eamusic.dartmouth.edu/~larry/algoCompClass/readings/ames/ames_automated_composition.pdf")], "RAMPE")
f("NUEE", "cmp_nuee", "1986", "Craig Reynolds ; Tim Blackwell et Michael Young pour l'usage musical (2004)",
  "6 oiseaux suivent trois règles : rester près du groupe, aller dans la même direction, ne pas se cogner. Personne ne commande, et pourtant une nuée se forme. Leur hauteur dans le ciel donne la note, leur position donne la gauche et la droite. Chacun chante à son propre rythme. Au casque, les bips traversent la pièce.",
  [("Boids", W + "Boids"), ("T. Blackwell, M. Young, « Self-organised music », Organised Sound 9, 2004", None)], "BIPS VOL")
f("CELLULES", "cmp_cellules", "1970", "John Conway (jeu de la vie) ; Nathan Thompson (HighLife) ; Stephen Wolfram (règles 30 et 90)",
  "Une grille de 16 pas et 8 notes, où chaque case allumée joue. De temps en temps, toute la grille se réécrit : une case s'allume si elle a trois voisines, reste allumée avec deux ou trois, et s'éteint sinon. La boucle change donc toute seule, avec des motifs qui naissent, bougent et meurent. Deux autres règles font descendre un triangle fractal ou du chaos.",
  [("Conway's Game of Life", W + "Conway%27s_Game_of_Life"), ("Highlife", W + "Highlife_(cellular_automaton)"), ("Rule 90", W + "Rule_90")], "MUTANT")
f("EUCLIDE", "cmp_euclide", "2004", "Godfried Toussaint, d'après Euclide (vers 300 av. J.-C.)",
  "Comment répartir 5 coups sur 13 pas le plus régulièrement possible ? La réponse vient d'un des plus vieux algorithmes connus, celui d'Euclide, et elle redonne des rythmes traditionnels du monde entier. Ici, trois cercles de longueurs différentes tournent ensemble. Ils se décalent sans arrêt et ne se retrouvent qu'au bout de 22 secondes, ou de plus de 5 minutes.",
  [("G. Toussaint, « The Euclidean Algorithm Generates Traditional Musical Rhythms », 2005 (PDF)", "https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf"), ("Euclidean rhythm", W + "Euclidean_rhythm")], "13 8 16")
f("MORSE", "cmp_morse", "1851, 1906 et 1921", "Eugène Prouhet, Axel Thue et Marston Morse",
  "On écrit le numéro de chaque pas en 0 et en 1, et on compte les 1 : pair ou impair. Cette question toute bête donne une suite qui ne se répète jamais, et où aucun motif ne revient trois fois de suite. En la lisant à trois vitesses, on place trois sons. Le groove a l'air cassé, presque joué à la main, mais il n'y a aucun hasard : il est toujours le même.",
  [("Thue-Morse sequence", W + "Thue%E2%80%93Morse_sequence"), ("J. Shallit, université de Waterloo (PDF)", "https://cs.uwaterloo.ca/~shallit/Talks/piday2.pdf")], "CASSE")

# ---------------------------------------------------------------- à l'écoute (faire.sh nouveaux)
f("LARSEN", "alg_larsen", "vers 1910", "Søren Larsen (l'effet) ; Julius O. Smith (la boucle guitare et ampli) ; choix de l'harmonique : maison",
  "On approche un micro de son enceinte : le son tourne en rond, grossit à chaque tour et devient un sifflement. HARMON. choisit la hauteur où il accroche, GAIN la violence. MICRO fait bouger le micro : le sifflement lâche une hauteur et saute sur une autre.",
  [("J. O. Smith, « Amplifier Feedback », Physical Audio Signal Processing", JOS + "pasp05/Amplifier_Feedback.html"), ("Audio feedback", W + "Audio_feedback")], "ACCROCHE")
f("SYRINX", "alg_syrinx", "2011 (le modèle lu)", "Gabriel Mindlin et son équipe (Buenos Aires)",
  "Un oiseau chante avec deux gestes : il souffle, et il tend un muscle. Selon que la tension vient avant ou après le souffle, la syllabe monte, descend ou fait une bosse. Ici, un vrai petit modèle de sa gorge vibre et se tait selon la pression. Très vite, on n'entend plus un oiseau mais un insecte.",
  [("E. Arneodo, Y. Sanz Perl, G. Mindlin, « Acoustic signatures of sound source-tract coupling », 2011", "https://pmc.ncbi.nlm.nih.gov/articles/PMC3909991"), ("E. Arneodo et al., « Prosthetic Avian Vocal Organ », PLoS Comput. Biol., 2012", "https://pmc.ncbi.nlm.nih.gov/articles/PMC3386162")], "MERLE")
f("RESSORT", "alg_ressort", "2009", "Vesa Välimäki, Jonathan Abel, Julius O. Smith ; Julian Parker (réverbération à ressort)",
  "Dans un ressort, les aigus voyagent plus vite que les graves. Un simple clic en ressort étalé : l'aigu d'abord, le grave ensuite, et on entend « piou », comme un laser de film. Ici, 24 petits filtres retardent chaque hauteur différemment, et le son refait le tour plusieurs fois.",
  [("J. Parker, « Efficient Dispersion Generation Structures for Spring Reverb Emulation », 2011 (PDF)", "https://acris.aalto.fi/ws/portalfiles/portal/13004391/art_10.1155_2011_646134.pdf"), ("V. Välimäki, J. Abel, J. O. Smith, « Spectral Delay Filters », JAES 57, 2009", None)], "PIOU")
f("HEXA", "alg_hexa", "1980", "Roland, pour la TR-808 ; étude du circuit : Kurt Werner, Jonathan Abel, Julius O. Smith (2014)",
  "La cymbale de la TR-808 n'est pas du bruit : ce sont six ondes carrées volontairement désaccordées, dont on ne garde que l'aigu. Ça grésille comme du métal. Ici la note déplace les six ondes ensemble, et FER les multiplie entre elles pour un son plus dur.",
  [("K. Werner, J. Abel, J. O. Smith, « The TR-808 Cymbal », ICMC-SMC, 2014 (PDF)", "https://speech.di.uoa.gr/ICMC-SMC-2014/images/VOL_2/1453.pdf"), ("G. Reid, « Practical Cymbal Synthesis », Sound On Sound, 2002", "https://www.soundonsound.com/techniques/practical-cymbal-synthesis")], "CYMBALE")
f("SPIRALE", "alg_spirale", "1964", "Roger Shepard ; Jean-Claude Risset pour la montée continue",
  "Une illusion : le son monte sans arrêt et n'arrive jamais. Plusieurs sons montent ensemble, espacés du même intervalle. Celui du haut s'éteint doucement pendant qu'un autre naît en bas, et l'oreille ne remarque pas l'échange. C'est l'escalier sans fin, idéal avant un drop.",
  [("Shepard tone", "https://mathworld.wolfram.com/ShepardTone.html"), ("Shepard/Risset tones, université de Southampton", "https://blog.soton.ac.uk/soundwaves/hearing-sounds/2-shepardrisset-tones/")], "MONTEE")
f("SYNC", "alg_sync", "années 1970 ; calcul de 2010", "inventeur non trouvé ; calcul : Jari Kleimola, Victor Lazzarini, Joseph Timoney, Vesa Välimäki",
  "Une première onde donne la note. Une deuxième, plus rapide, est obligée de repartir de zéro à chaque tour de la première. Quand on accélère la deuxième, la note ne bouge pas mais le timbre se déchire. C'est le lead qui hurle des synthés analogiques.",
  [("J. Kleimola et al., « Phaseshaping Oscillator Algorithms for Musical Sound Synthesis », SMC, 2010 (PDF)", "https://mural.maynoothuniversity.ie/4100/1/SMC2010.pdf"), ("Oscillator sync", W + "Oscillator_sync")], "DECHIRE")
f("POKEY", "alg_pokey", "1979", "Atari (puce POKEY)",
  "Les vieilles consoles n'avaient pas de vrai bruit : elles lisaient une suite de 0 et de 1 qui semble due au hasard, mais qui se répète. Très courte, la suite devient une note métallique. En sautant des chiffres, on tombe sur un autre motif : chaque DIVISEUR est un autre timbre.",
  [("POKEY", W + "POKEY")], "PUCE")


def main():
    """recopie année, auteur et sources dans l'en-tête des fichiers C (le code n'est pas touché)"""
    d = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../firmware/src/algos"))

    def row(label, text):
        lines = textwrap.wrap(text, 100, break_on_hyphens=False, break_long_words=False)
        return " * %-10s %s\n" % (label, lines[0]) + "".join(" *            %s\n" % x for x in lines[1:])
    for x in F.values():
        p = os.path.join(d, x["fichier"] + ".c")
        s = open(p, encoding="utf-8").read()
        new = row("Année", x["an"]) + row("Auteur", x["auteur"] + ".")
        for i, (label, url) in enumerate(x["sources"]):
            new += row("Source %d" % (i + 1), label + (" : " + url if url else ""))
        s, n = re.subn(r"(?: \* Année .*\n(?: \*            .*\n)*)? \* Auteur .*\n(?: \*            .*\n)*(?: \* Source \d .*\n(?: \*            .*\n)*)+", lambda m: new, s, count=1)
        assert n == 1, p
        open(p, "w", encoding="utf-8").write(s)


if __name__ == "__main__":
    main()
