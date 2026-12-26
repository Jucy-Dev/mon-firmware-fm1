# L'interface : boutons, potards et pages

Interface du firmware pour le M-VAVE FM-1 : **34 algos** ([liste](../algos.md)) choisis avec le potard **ALGORITHM**, un accueil qui explique
l'algo en cours, et des pages de réglages communes à tous. Ce que chaque réglage fait au son : [Comment ça marche](../comment-ca-marche.md).

<img src="img/machine.png" width="680" alt="La maquette : le FM-1 dessiné, avec ses 8 potards, ses 14 boutons, ses 27 touches et son écran">

## Les commandes en bref

### Boutons

| Bouton | 1er appui | 2e appui |
|---|---|---|
| **HOME** | [accueil](#accueil) | — |
| **SEL** | [ALGO](#algo--les-réglages-de-lalgo) | [MOD](#mod--le-mouvement-de-la-hauteur) |
| **EDIT** | [MIX](#mix--le-mélange) | [FILT](#filt--le-filtre) |
| **ENV** / **LFO** | [ENV](#env--lenveloppe-du-volume) / [LFO](#lfo--le-mouvement-lent) | — |
| **FX** | [FX](#fx--les-effets) | [SLICE](#slice--le-découpage) |
| **GLO** | [PRST](#prst--les-réglages-du-preset) | — |
| **ARP** | [ARP](#arp--larpégiateur) | [COMPO](#compo--la-composition) |
| **SEQ** | [STEP](#step--les-notes-de-la-boucle) | [SEQ](#seq--les-réglages-de-la-boucle) |
| **PLAY/STOP** | lance ou arrête la boucle, ou la composition (sans changer de page) | |
| **REC** | arme ou désarme l'enregistrement (sans changer de page) | |
| **SAVE** | affiche « A VENIR » : les sons retouchés ne s'enregistrent pas ([ce que le FM-1 retient](#ce-que-le-fm-1-retient)) | |

### Potards

| Potard | Sur l'accueil | Sur une page |
|---|---|---|
| **ALGORITHM** | choisit l'algo ([pop-up](#choisir-un-algo)) | change le réglage choisi par SELECT |
| **PRESETS** | change de preset : la ligne du bas défile | change de preset ([pop-up](#changer-de-preset) d'1 s) |
| **SELECT** | ouvre la page ALGO | passe d'un réglage à l'autre (souligné en rose), puis à la page suivante |
| **KNOB 1 à 4** | ouvrent la page ALGO | les 4 réglages de la page, de gauche à droite |
| **MASTER** | volume général | volume général |

### Gestes à deux mains

| Geste | Effet |
|---|---|
| **EDIT maintenu + une touche** | OP1 ALGO, OP2 MOD, OP3 MIX, OP4 FILT, OP5 ENV, OP6 LFO, PIT la hauteur (PITCH), GLO PRST ; **MONO** et **POLY** : le mode de voix, avec un pop-up. Sans EDIT, ces touches jouent leur note |
| **OCT maintenu + ALGORITHM** | transposition, ±12 demi-tons, avec un pop-up |
| **HOME maintenu** | la version, la batterie, les auteurs et la licence |
| **REC maintenu 2 s**, ou **REC maintenu + PLAY/STOP 1 s** | efface les notes de la boucle : pop-up `{ CLEAR ? }`, une barre se remplit ; lâcher avant, ou jouer une touche = rien |

OCT− et OCT+ seuls changent d'octave (±3). Leur LED clignote lentement à ±1, vite à ±2, reste allumée à ±3.

---

## Démarrage

<img src="img/demarrage.gif" width="300" alt="Des lignes plates se déchirent, puis TOXIC se recale par tranches, avec by Psychollapse dessous">

À l'allumage, neuf lignes se déchirent et le nom se recale par tranches. L'animation dure 3,6 secondes, dont 2 pour lire le nom ; **n'importe quelle touche la passe**.

### Ce que le FM-1 retient

Le FM-1 retrouve à l'allumage l'algo, le preset, la composition, la boucle, le tempo et le choix de l'horloge. Pour qu'il les retienne, arrête la boucle et attends une minute
avant d'éteindre. Un son retouché, lui, revient à son preset.

---

## Accueil

**Bouton HOME.** Il sert à **comprendre l'algo en cours d'un coup d'œil**.

<img src="img/00-accueil.png" width="300" alt="Accueil de LOGIC : nom, TIMBRE - NUMERIQUE, 05/34, l'onde en bits, trois lignes d'explication, et en bas le preset 01 4 OPS et le suivant"> <img src="img/01-accueil-nappe.png" width="300" alt="Accueil de LORENZ : le papillon chaotique et son explication"> <img src="img/02-accueil-compo.png" width="300" alt="Accueil d'EUCLIDE, joué avec LOGIC : trois cercles de longueurs différentes">

De haut en bas :
- le **nom** de l'algo et le tempo ;
- son **type** : TIMBRE ou COMPO, et sa famille ; à droite, son numéro. Si une composition joue, l'autre nom s'affiche là : `+ LOGIC` ou `+ MARKOV` ;
- une **animation propre à l'algo**, faite avec le vrai signal ou le vrai état : le filtre d'ACID qui s'ouvre devant l'onde, la boucle de bruit de
  KARPLUS qui s'use, le papillon de LORENZ, les créatures de LENIA, les cercles d'EUCLIDE... Les autres montrent leur onde ;
- une **explication** en une ou deux phrases ;
- tout en bas, le preset choisi entre accolades et le suivant. Un point rose = preset commun à tous les algos.

L'animation n'est **que** sur l'accueil : les pages de réglages gardent leurs propres dessins.

### Choisir un algo

<img src="img/03-popup-algo.png" width="300" alt="Pop-up d'algo : NOISE, { 05 LOGIC }, WALSH, puis TIMBRE - NUMERIQUE et la phrase Deux ondes mélangées bit à bit">

Tourner **ALGORITHM** sur l'accueil change le son tout de suite. Le pop-up montre l'algo choisi, ses voisins, son type et **une phrase**. Il reste
2,2 s, le temps de lire.
- Un **preset commun** suit d'un algo à l'autre : on compare. Sinon, l'algo prend son premier preset.
- Une **composition** garde le timbre qu'on avait **avant le geste** ; son preset s'appelle alors `LIBRE`.

### Changer de preset

<img src="img/04-popup-preset.png" width="300" alt="Pop-up de preset sur la page FILT assombrie : 01 4 OPS, { 02 TOLE }, 03 CONSOLE">

Sur l'accueil, la ligne du bas défile. Sur une page, un pop-up montre le preset, le précédent et le suivant pendant 1 s ; la page est assombrie
derrière.

---

## Les pages de réglages

En haut, les onglets : la page ouverte est en blanc, soulignée en rose. En bas : le preset, l'algo et le numéro de la page. Les réglages en une
ligne au-dessus des potards (FINE, TYPE, DELAY...) se choisissent avec SELECT et se changent avec ALGORITHM.

### ALGO : les réglages de l'algo

**SEL**, 1er appui. La seule page qui **change avec l'algo** : ses trois premiers potards portent les noms de ses réglages.

<img src="img/05-algo.png" width="300" alt="Page ALGO de LOGIC : RAPPORT, OPERAT., BITS, PITCH, et FINE, SCOOP au-dessus">

| Réglage | Sens |
|---|---|
| KNOB 1 à 3 | les 3 réglages de l'algo ([liste](../algos.md)) ; pour une composition, les siens |
| KNOB 4 | **PITCH** : hauteur, ±24 demi-tons |
| SELECT | **FINE** : accord fin, ±50 centièmes ; **SCOOP** : la note part plus bas et remonte |

### MOD : le mouvement de la hauteur

**SEL**, 2e appui.

<img src="img/06-mod.png" width="300" alt="Page MOD : une chute de hauteur, TYPE DROP">

**TYPE** (OFF, DROP, RISE, SIREN, RAND, OPEN, MORPH), **AMOUNT** l'écart, **SPEED** la vitesse, **SHAPE** la courbe ; SELECT : **DELAY**, l'attente avant
le mouvement (à fond, REL : au lâcher de la touche).

### MIX : le mélange

**EDIT**, 1er appui.

<img src="img/07-mix.png" width="300" alt="Page MIX : quatre jauges OSC NOISE RING ROUGH">

**OSC** le niveau de l'algo, **NOISE** du bruit, **RING** la modulation en anneau (métallique), **ROUGH** la rugosité (tremblement rapide).

### FILT : le filtre

**EDIT**, 2e appui.

<img src="img/08-filt.png" width="300" alt="Page FILT : courbe d'un passe-bas résonant, TYPE LP, ACCNT, ALGO">

**CUTOFF**, **RESO**, **ENV** l'ouverture à chaque note, **DECAY** la refermeture ; SELECT : **TYPE** (LP acid, BP cri, HP, **OFF** : l'algo nu),
**ACCNT** la part due à la force de frappe, **ALGO** la variante d'acid (WOW, GROWL, VOWEL, CRUSH, SING, PING, WAH, COMB).

### ENV : l'enveloppe du volume

<img src="img/09-env.png" width="300" alt="Page ENV : courbe ADSR">

**ATTACK**, **DECAY**, **SUSTAIN**, **RELEASE**.

### LFO : le mouvement lent

<img src="img/10-lfo.png" width="300" alt="Page LFO : une onde lente entre gauche et droite">

**RATE**, **DEPTH**, **DEST** (PITCH, FILT, PAN pour gauche ↔ droite), **WAVE** (SIN, TRI, SAW, SQR, S&H).

### FX : les effets

**FX**, 1er appui.

<img src="img/11-fx.png" width="300" alt="Page FX : la chaîne DRIVE CRUSH DELAY REVERB">

**DRIVE** la saturation, **CRUSH** le son numérique abîmé, **DELAY** l'écho, **REVERB** la réverbération.

### SLICE : le découpage

**FX**, 2e appui.

<img src="img/12-slice.png" width="300" alt="Page SLICE : le motif de 16 pas ouverts et fermés">

Découpe le son en rythme (le SLICER de Felucca). **MODE** (OFF, GATE, STUT), **PAT** le motif 1 à 16, **RATE**, **DEPTH**. C'est un réglage de la
**piste**, pas du preset.

### PRST : les réglages du preset

**GLO**.

<img src="img/13-prst.png" width="300" alt="Page PRST : le nom du preset et la place des voix entre L et R">

**VOLUME**, **MODE** (MONO ou POLY), **SPREAD** la largeur stéréo, **TAG** la famille du preset.

---

## ARP : l'arpégiateur

**ARP**, 1er appui.

<img src="img/14-arp.png" width="300" alt="Page ARP : un arpège montant et descendant sur deux octaves">

L'arpégiateur de Felucca : les notes tenues sont jouées l'une après l'autre, calées sur le tempo. **MODE** (OFF, UP, DN, UPDN, RND, ORD, REPEAT, DNUP,
UP+8, CONV, DIVG, PINKY, THUMB, WALK, CHORD), **RATE**, **OCT** 1 à 4, **GATE** la durée de chaque note.

## COMPO : la composition

**ARP**, 2e appui.

<img src="img/15-compo.png" width="300" alt="Page COMPO : MARKOV joué avec LOGIC, potards COMPO MODELE LIBERTE SILENCES">

**COMPO** choisit la composition ou la coupe (OFF), **sans toucher au timbre** ; KNOB 2 à 4 sont ses trois réglages. Une composition remplace la
boucle du séquenceur tant qu'elle joue.

---

## Séquenceur

Une boucle de notes sur une seule piste, enregistrée au clavier puis rejouée. 

| Bouton | Effet |
|---|---|
| **PLAY/STOP** | lance ou arrête |
| **REC** | **boucle lancée** : enregistrement en direct, chaque note est calée sur le pas le plus proche, une note tenue dure plusieurs pas. **Boucle arrêtée** : pas à pas, chaque note va dans le pas marqué, puis le marqueur avance. L'état REC, en haut à droite, clignote en violet |

Les LED des touches s'allument quand leur note sonne.

### STEP : les notes de la boucle

**SEQ**, 1er appui.

<img src="img/16-step.png" width="300" alt="Page STEP en lecture : une barre par note, le pas joué en clair, un tiret sous le pas 3"> <img src="img/17-step-rec.png" width="300" alt="Page STEP à l'arrêt : le tiret sous le pas 8">

Une grille de 16 pas (64 au plus, sur 4 pages). Barre longue = note tenue ; barre épaisse = accent ; pointillé = slide ; colonne claire = le pas
qui joue ; tiret violet = le pas qu'on règle ou qu'on enregistre. **STEP** le pas, **NOTE**, **LONG** la durée en pas, **FLAG** (NONE, ACC, SLD, A+S).

### SEQ : les réglages de la boucle

**SEQ**, 2e appui.

<img src="img/18-seq.png" width="300" alt="Page SEQ : les 64 pas en 4 rangées">

Les 64 pas en 4 rangées de 16. **BPM** 40 à 240, **LEN** 8, 16, 32 ou 64 pas, **SWING**, **GATE** la durée de chaque note dans son pas. Un pas vaut
toujours une double croche.

SELECT : **CLOCK**, qui donne le tempo.

| CLOCK | Le tempo vient de |
|---|---|
| **INT** | le FM-1 : réglage BPM |
| **USB** | l'ordinateur, par le câble USB |
| **TRS** | une machine branchée sur l'entrée MIDI TRS, une boîte à rythmes par exemple |

En USB et TRS, le FM-1 suit aussi le départ et l'arrêt de l'autre machine. BPM affiche le tempo reçu et ne se règle plus à la main ; l'accueil écrit
`USB 128 BPM`. Sans horloge, la lecture s'arrête et l'écran affiche `PAS D'HORLOGE USB` ou `PAS D'HORLOGE TRS`.

### Effacer la boucle, transposer

<img src="img/19-popup-clear.png" width="300" alt="Pop-up CLEAR avec sa barre de progression"> <img src="img/20-popup-transpose.png" width="300" alt="Pop-up TRANSPOSE +5">
