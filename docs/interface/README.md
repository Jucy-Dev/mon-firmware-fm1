# L'interface : boutons, potards et pages

Interface du firmware pour le M-VAVE FM-1 : **34 algos** ([liste](../algos.md)) choisis avec le potard **ALGORITHM**, un accueil qui explique
l'algo en cours, et des pages de réglages communes à tous. Ce que montre chaque écran et ce que chaque réglage fait au son :
[Comment ça marche](../comment-ca-marche.md).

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
| **ARP** | [ARP](#arp--larpégiateur) | — |
| **SEQ** | [STEP](#step--les-notes-de-la-boucle) | [SEQ](#seq--les-réglages-de-la-boucle) |
| **PLAY/STOP** | lance ou arrête la boucle (sans changer de page) | |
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

<img src="img/demarrage.gif" width="300" alt="Des traits remplissent tout l'écran en se déchirant, puis TOXIC se recale par tranches, avec by Psychollapse dessous">

À l'allumage, une ligne s'ouvre en traits qui remplissent tout l'écran et se déchirent, puis le nom se recale par tranches. L'animation dure 3,6 secondes, dont 2 pour lire le nom ; **n'importe quelle touche la passe**.

### Ce que le FM-1 retient

Le FM-1 retrouve à l'allumage l'algo, le preset, la boucle, le tempo et le choix de l'horloge. Pour qu'il les retienne, arrête la boucle et attends une minute
avant d'éteindre. Un son retouché, lui, revient à son preset.

---

## Accueil

**Bouton HOME.** Il sert à **comprendre l'algo en cours d'un coup d'œil**.

<img src="img/00-accueil.png" width="300" alt="Accueil de LOGIC : nom, tempo, FX, un vitrail de bits, l'explication, et en bas le preset 01 4 OPS"> <img src="img/01-accueil-nappe.png" width="300" alt="Accueil de LORENZ : le papillon chaotique et son explication"> <img src="img/02-accueil-metal.png" width="300" alt="Accueil de RESSORT : quand chaque hauteur sort du ressort, tour après tour">

De haut en bas :
- le **nom** de l'algo et le **tempo**, en grand ;
- sa **famille** (LEAD, NAPPE, METAL ou FX) ; à droite, l'horloge USB ou TRS quand elle est choisie ;
- une **animation propre à l'algo**, sur toute la largeur. Elle montre l'image que le son évoque et bouge avec les notes : la bouche de CROISEE, la
  harpe de KARPLUS, les pendules d'ADDITIF, l'oiseau de SYRINX qui écrit son chant, le papillon de LORENZ, la spirale sans fin de SPIRALE... ;
- une **explication** en une ou deux phrases ;
- tout en bas, le preset choisi entre accolades, son numéro en violet.

L'animation n'est **que** sur l'accueil : les pages de réglages gardent leurs propres dessins.

### Choisir un algo

<img src="img/03-popup-algo.png" width="300" alt="Pop-up d'algo : PHISEM, { 25 LOGIC }, POKEY, puis FX et la phrase Du métal sale de vieille console">

Tourner **ALGORITHM** sur l'accueil change le son tout de suite. Les algos se suivent par usage : les **leads**, les **nappes**, le **métal**, puis les
**bruitages et FX**. Le pop-up montre l'algo choisi, ses voisins, sa famille et **une phrase**. Il reste
2,2 s, le temps de lire.
- Un **preset commun** suit d'un algo à l'autre : on compare. Sinon, l'algo prend son premier preset.

### Changer de preset

<img src="img/04-popup-preset.png" width="300" alt="Pop-up de preset sur la page FILT assombrie : 01 4 OPS, { 02 TOLE }, 03 CONSOLE">

Sur l'accueil, la ligne du bas défile. Sur une page, un pop-up montre le preset, le précédent et le suivant pendant 1 s ; la page est assombrie
derrière.

---

## Les pages de réglages

En haut, les onglets : la page ouverte est en blanc, soulignée en rose. En bas : le preset et l'algo. Les réglages en une
ligne au-dessus des potards (SCOOP, TYPE, DELAY...) se choisissent avec SELECT et se changent avec ALGORITHM.

### ALGO : les réglages de l'algo

**SEL**, 1er appui. La seule page qui **change avec l'algo** : ses trois premiers potards portent les noms de ses réglages.

<img src="img/05-algo.png" width="300" alt="Page ALGO de LOGIC : RAPPORT, OPERAT., BITS, PITCH, et SCOOP au-dessus">

| Réglage | Sens |
|---|---|
| KNOB 1 à 3 | les 3 réglages de l'algo ([liste](../algos.md)) |
| KNOB 4 | **PITCH** : hauteur, ±24 demi-tons |
| SELECT | **SCOOP** : la note part plus bas et remonte |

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
**ACCNT** la part due à la force de frappe, **ALGO** la variante d'acid (ACID, WOW, GROWL, VOWEL, CRUSH, SING, PING, WAH, COMB).

### ENV : l'enveloppe du volume

<img src="img/09-env.png" width="300" alt="Page ENV : courbe ADSR">

**ATTACK** l'attaque, **DECAY** la descente, **SUST.** (sustain) le niveau tenu, **REL.** (release) la traîne après le lâcher.

### LFO : le mouvement lent

<img src="img/10-lfo.png" width="300" alt="Page LFO : une onde lente, DEST PAN">

**RATE** la vitesse, **DEPTH** la force, **DEST** ce qui bouge, **WAVE** la forme (SIN, TRI, SAW, SQR, S&H).

Le LFO va et vient autour de la valeur du potard. **DEST** propose 18 destinations :

| DEST | Ce qui bouge |
|---|---|
| **PITCH**, **FILT**, **PAN**, **VOL.** | la hauteur, le filtre, gauche ↔ droite, le volume |
| les 3 potards de l'algo | affichés sous leur nom, comme sur la page ALGO |
| **F.RESO**, **F.ENV**, **F.DEC** | la résonance, la force et la durée de l'enveloppe du filtre |
| **ROUGH**, **MOD** | la rugosité, l'AMOUNT de la page MOD |
| **ATTACK**, **DECAY**, **SUST.**, **REL.** | l'enveloppe du volume |
| **DELAY**, **REV.** | l'écho, la réverbération |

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

**ARP**.

<img src="img/14-arp.png" width="300" alt="Page ARP : un arpège montant et descendant sur deux octaves">

L'arpégiateur de Felucca : les notes tenues sont jouées l'une après l'autre, calées sur le tempo. **MODE** (OFF, UP, DN, UPDN, RND, ORD, REPEAT, DNUP,
UP+8, CONV, DIVG, PINKY, THUMB, WALK, CHORD), **RATE**, **OCT** 1 à 4, **GATE** la durée de chaque note.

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

Une grille de 16 pas (64 au plus, sur 4 pages). Barre longue, plus sombre après le premier pas = note tenue ; barre épaisse = accent ; pointillé = slide ; colonne claire = le pas
qui joue ; tiret violet = le pas qu'on règle ou qu'on enregistre. **STEP** le pas, **NOTE**, **LONG** la durée en pas, **FLAG** (NONE, ACC, SLD, A+S).
**ALGORITHM** passe d'un pas à l'autre, même après avoir réglé une note avec les potards.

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

En USB et TRS, le FM-1 suit aussi le départ et l'arrêt de l'autre machine. BPM affiche le tempo reçu et ne se règle plus à la main ; l'accueil l'affiche
aussi, avec `USB` ou `TRS` dessous. Sans horloge, la lecture s'arrête et l'écran affiche `PAS D'HORLOGE USB` ou `PAS D'HORLOGE TRS`.

### Effacer la boucle, transposer

<img src="img/19-popup-clear.png" width="300" alt="Pop-up CLEAR avec sa barre de progression"> <img src="img/20-popup-transpose.png" width="300" alt="Pop-up TRANSPOSE +5">
