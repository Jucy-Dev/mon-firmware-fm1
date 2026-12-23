# Les algos

> Le firmware propose **34 algos** : 27 **timbres**, qui fabriquent un son, et 7 **compositions**, qui choisissent les notes. Liste validée à
> l'écoute le 2026-12-23. Le détail de chacun (idée, calcul, auteur, sources, potards, coût) est **en tête de son fichier**, dans
> `firmware/src/algos/` : un fichier par algo.

On choisit l'algo avec le potard **ALGORITHM**, sur l'accueil. La liste est rangée par famille, timbres d'abord.

## Les timbres

« Voix » : combien de notes à la fois, d'après une **estimation faite sur le Mac** (on suppose que le FM-1 tient 8 voix du moteur le plus cher de
Felucca, 309 instructions). À mesurer sur la machine.

| N° | Algo | Famille | En une phrase | Potards A, B, C | Instr. | Voix | Fichier |
|---|---|---|---|---|---|---|---|
| 01 | **ACID** | classique | Une scie ou un carré dans un filtre qui couine. | CUTOFF, RESO, DRIVE | — | 8 | `alg_acid.c` |
| 02 | **FM** | classique | Une onde en fait vibrer une autre : du métal. | RATIO, INDEX, RING | — | 8 | `alg_fm.c` |
| 03 | **BITMASK** | classique | Un sinus coupé en 16 tranches, chacune modifiée. | MASK, SCAN, SOUFFLE | — | 8 | `alg_bitmask.c` |
| 04 | **NOISE** | classique | Du bruit blanc sculpté par le filtre. | CUTOFF, RESO, DRIVE | — | 8 | `alg_noise.c` |
| 05 | **LOGIC** | numerique | Deux ondes mélangées bit à bit : XOR, AND, OR. | RAPPORT, OPERAT., BITS | 60 | 8 | `alg_logic.c` |
| 06 | **WALSH** | numerique | Une somme d'ondes carrées à deux valeurs. | NUMERO, LARGEUR, DANSE | 63 | 8 | `alg_walsh.c` |
| 07 | **BYTEBEAT** | numerique | Une formule de calcul jouée comme un son. | FORMULE, DECAL 1, DECAL 2 | 39 | 8 | `alg_byte.c` |
| 08 | **FBAM** | numerique | Une onde dont le volume se module lui-même. | BOUCLE, RETARD, HETERO | 95 | 8 | `alg_fbam.c` |
| 09 | **FEEDFM** | numerique | Une FM qui se module avec sa propre sortie. | RETRO, RAPPORT, INDICE | 45 | 8 | `alg_feedfm.c` |
| 10 | **MODFM** | brillant | Une FM lisse : les harmoniques montent ensemble. | RAPPORT, INDICE, DESACC. | 55 | 8 | `alg_modfm.c` |
| 11 | **DSF** | brillant | Une infinité d'harmoniques en une seule formule. | RAPPORT, BRILLANT, BATTEM. | 82 | 8 | `alg_dsf.c` |
| 12 | **VPS** | brillant | Un cosinus dont on tord la lecture. | PLI, HAUTEUR, NET | 83 | 8 | `alg_vps.c` |
| 13 | **FOLD** | brillant | Une onde dont les sommets se replient. | PLIS, SYMETRIE, DURETE | 56 | 8 | `alg_fold.c` |
| 14 | **TERRAIN** | brillant | Un point tourne sur un relief : l'altitude sonne. | RAYON, ORBITE, DERIVE | 63 | 8 | `alg_terrain.c` |
| 15 | **ADDITIF** | brillant | 16 sinus empilés, qui dérivent peu à peu. | DERIVE, BRILLANT, EXTINCT. | 414 | 4 | `alg_additive.c` |
| 16 | **VOSIM** | voix | Des petites bosses, puis du silence : un nez. | FORMANT, BOSSES, CHUTE | 42 | 8 | `alg_vosim.c` |
| 17 | **CROISEE** | voix | Une voix invisible sculpte du vent ou du feu. | VOYELLE, NETTETE, MATIERE | 689 | 3 | `alg_croisee.c` |
| 18 | **GENDYN** | chaotique | L'onde se redessine au hasard à chaque tour. | PAS, DERIVE, POINTS | 32 | 8 | `alg_gendyn.c` |
| 19 | **RUNGLER** | chaotique | Deux ondes se bousculent via 8 bits de mémoire. | HORLOGE, CHAOS, COMPAR. | 38 | 8 | `alg_rungler.c` |
| 20 | **PULSAR** | chaotique | Des grains espacés : du battement au drone. | TRAINS, CYCLES, TROUS | 43 | 8 | `alg_pulsar.c` |
| 21 | **BANDES** | metal | Verre, barre ou bol : frappé ou frotté. | MATIERE, TENUE, ARCHET | 286 | 6 | `alg_banded.c` |
| 22 | **KARPLUS** | metal | Une corde de bruit qui tourne en rond. | CASSE, TENUE, MUTATION | 46 | 8 | `alg_karplus.c` |
| 23 | **MESH** | metal | Une vraie petite peau de 64 points. | TENUE, TENSION, ENDROIT | 2172 | 1 | `alg_mesh.c` |
| 24 | **PHISEM** | metal | Des grains qui s'entrechoquent dans une coque. | DENSITE, COQUE, RESO | 77 | 8 | `alg_phisem.c` |
| 25 | **SUBHARM** | nappe | La note divisée par 2, 3, 4 : un accord dessous. | VOIX, SCIE, MOUVEM. | 355 | 5 | `alg_subharm.c` |
| 26 | **LORENZ** | nappe | Un papillon chaotique pilote toute la nappe. | VITESSE, PROFOND., DESACC. | 245 | 7 | `alg_lorenz.c` |
| 27 | **LENIA** | nappe | Des créatures floues règlent 8 harmoniques. | ESPECE, VITESSE, ETIRE | 228 | 6 | `alg_lenia.c` |

**Comment un timbre joue** : il remplace l'onde au début de la chaîne du moteur TOXIC. Le MIX, le FILTRE, le DRIVE, le RING, le ROUGH et le MOD
marchent donc avec tous (voir [`moteur.md`](moteur.md)). Un preset « nu » a le filtre sur OFF.

## Les compositions

| N° | Algo | Famille | En une phrase | Potards A, B, C | Fichier |
|---|---|---|---|---|---|
| 28 | **MARKOV** | melodie | Il apprend un riff et le continue à sa façon. | MODELE, LIBERTE, SILENCES | `cmp_markov.c` |
| 29 | **PLANTES** | melodie | Une phrase qui pousse comme une plante. | PLANTE, ANGLE, POUSSE | `cmp_plantes.c` |
| 30 | **MARCHE** | melodie | Une mélodie sombre qui rampe vers le grave. | MODE, ATTRACT., LENTEUR | `cmp_marche.c` |
| 31 | **NUEE** | melodie | 6 oiseaux : leur vol donne note et panoramique. | COHESION, SEPARE, VITESSE | `cmp_nuee.c` |
| 32 | **CELLULES** | rythme | Une boucle de 16 pas qui se réécrit seule. | REGLE, EVOLUT., GRAINES | `cmp_cellules.c` |
| 33 | **EUCLIDE** | rythme | Trois cercles de longueurs différentes. | LONGUEUR, DENSITE, DECALAGE | `cmp_euclide.c` |
| 34 | **MORSE** | rythme | Un groove cassé qui ne se répète jamais. | LECTURE, METAL, BASE | `cmp_morse.c` |

**Règles** (décidées le 2026-12-23) :
- une composition joue **avec le timbre en cours** : LOGIC puis MARKOV = MARKOV joué par LOGIC ;
- en tournant ALGORITHM, on traverse d'autres timbres : c'est celui d'**avant le geste** qui reste ;
- ses **presets** chargent leur propre timbre : MARKOV « HYPNO » avec GENDYN, PLANTES « FLOCON » avec KARPLUS (réglages de l'utilisateur) ;
- la page **COMPO** (ARP, 2e appui) choisit, règle ou coupe la composition sans toucher au timbre ;
- EUCLIDE et MORSE jouent un kick, une caisse et **le timbre en cours** à la place du métal ;
- sous une composition, l'attaque et l'extinction trop longues d'un son sont raccourcies : sinon il n'a pas le temps de naître en une double
  croche. MARCHE, plus lente, les laisse telles quelles.

## Les presets

- **279 presets propres** : les 193 de la banque TOXIC, rangés sous ACID, FM, BITMASK et NOISE, et 86 pour les autres algos.
- **8 presets communs**, proposés à chaque algo quand ils ont un sens : NU, NAPPE, ACID, CRI, RING, LASER, SIRENE, CRUSH. Ils gardent le réglage
  de l'algo et changent le filtre, la saturation, l'enveloppe et le mouvement. Changer d'algo **garde** un preset commun : on compare.
- Exclusions voulues : pas de RING pour FBAM, pas d'ACID ni de CRUSH pour WALSH (avis de l'utilisateur), pas de NAPPE sur un son frappé.

Textes, réglages et presets sont dans `proto/maquette/liste.py`.

## Algos essayés puis retirés

| Retiré | Pourquoi | Il reste |
|---|---|---|
| FOF | premier à supprimer selon l'utilisateur | VOSIM |
| PAF | l'algo que VOSIM imite le mieux (mesuré sur 220 réglages), deux fois plus cher ; il vit encore dans CROISEE | VOSIM |
| Bloc 3D | même son frappé que MESH, moins d'une voix | MESH |
| Automate cellulaire (timbre) | même métier que LENIA, moins fluide | LENIA |
| Bitmask « maison » | l'utilisateur préfère la première version | BITMASK |
| Hénon et Chua, synthèse scannée, Kuramoto, circle map | « peut-être » à l'écoute, proches de LORENZ, GENDYN, SUBHARM et FEEDFM | — |
| Wavesets | ne tient pas en mémoire (2 Ko par voix) | — |
| RAVE, diffusion, Transformers | réseaux de neurones : des centaines de fois trop gros | — |

## Années, auteurs, sources

La **fiche** de chaque algo (année, auteur, explication sans jargon, 3 sources au plus) est dans `proto/maquette/fiches.py`. C'est la référence :
`python3 proto/maquette/fiches.py` recopie année, auteur et sources dans l'en-tête des fichiers C. On les lit, avec un son par algo, dans la page
d'écoute `build/proto/maquette/ecoute.html` (`proto/maquette/faire.sh`).

Les liens ont été vérifiés le 2026-12-23. Une source **sans adresse** est la publication d'origine, citée sans avoir été relue. Les années
d'invention sont parfois approchées : LOGIC et FOLD (la décennie), RUNGLER (décrit en 2009, créé avant).

## Ajouter un algo

1. Un fichier `firmware/src/algos/alg_nom.c` (ou `cmp_nom.c`), avec l'en-tête : idée, calcul, auteur, **3 sources au plus**, potards, coût.
2. Une ligne **à la fin** de `ALGS[]` (`algos.c`) ou de `CMPS[]` (`compos.c`) : l'indice est le numéro rangé dans les presets.
3. Sa fiche dans `proto/maquette/fiches.py`, ses textes d'écran et ses presets dans `proto/maquette/liste.py`. L'ordre de cette liste est celui du potard : il peut changer sans rien casser.
4. `proto/maquette/faire.sh essais`, puis écouter dans la maquette.
