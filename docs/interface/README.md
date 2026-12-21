# Interface SFX — boutons et pages

Interface du firmware **SFX** (Psychollapse) pour le M-VAVE FM-1 : un seul instrument, le moteur
**TOXIC** (fichier `eng_sfx.c`), une banque de presets, 8 pages de réglages du son et 2 pages de
séquenceur.

> **État : maquette.** Ces écrans sont des captures de la maquette de conception, pas encore du
> firmware. Les réglages et les valeurs affichés sont une première proposition (exemple : le
> preset `042 ACID HI`). Les couleurs et la police sont décrites dans la
> [charte graphique](../charte-graphique.md).

Les captures sont à l'échelle ×2 : l'écran réel du FM-1 fait 240 × 240 pixels.

## Les commandes en bref

### Boutons → pages

| Bouton | Page ouverte | Appui suivant |
|---|---|---|
| **HOME** | [Accueil](#accueil) : choix du preset | — |
| **SEL** | [OSC](#1-osc--loscillateur) | [MOD](#2-mod--le-mouvement-de-la-hauteur) |
| **EDIT** | [MIX](#3-mix--le-mélange) | [FILT](#4-filt--le-filtre) |
| **ENV** | [ENV](#5-env--lenveloppe-du-volume) | — |
| **LFO** | [LFO](#6-lfo--le-mouvement-lent) | — |
| **FX** | [FX](#7-fx--les-effets) | — |
| **GLO** | [PRST](#8-prst--les-réglages-du-preset) | — |
| **SAVE** | enregistre le preset en cours | — |
| **SEQ** | [STEP](#9-step--les-notes-de-la-boucle) : les notes de la boucle | [SEQ](#10-seq--les-réglages-de-la-boucle) : réglages de la boucle |
| **PLAY/STOP** | lance ou arrête la boucle (sans changer de page) | — |
| **REC** | arme ou désarme l'enregistrement (sans changer de page) | — |

Le FM-1 n'a pas de bouton « PRESET » : la page PRST passe par **GLO**.

### Potards

| Potard | Rôle |
|---|---|
| **KNOB 1 à 4** | les 4 réglages de la page affichée, de gauche à droite |
| **PRESETS** | change de preset (sur l'accueil : fait défiler la liste ; ailleurs : pop-up d'1 s) |
| **SELECT** | passe d'un réglage à l'autre (souligné en rose), puis à la page suivante |
| **ALGO** | modifie le réglage choisi par SELECT (interrupteurs, formes d'onde…) |

Les onglets en haut de chaque page montrent les 8 pages ; l'onglet actif est en grand, souligné
en rose. En bas : le preset en cours et le numéro de la page (`4/8`). Les pages du séquenceur ont
leurs 2 onglets à elles (STEP, SEQ) et leur numéro (`1/2`, `2/2`).

---

## Accueil

**Bouton HOME.**

<img src="img/00-accueil.png" width="360" alt="Accueil : Psychollapse, spectre, carrousel des presets 040 ACID à 044 STRIDENT, 042 ACID HI au centre">

- En haut : **Psychollapse** et le tempo.
- Le **spectre** du son en cours.
- Le **carrousel des presets** : tourner **PRESETS** fait défiler les noms de haut en bas. Le
  preset en cours est au centre, en grand, entre accolades violettes, son numéro devant son
  nom. Deux presets au-dessus et deux en dessous, de plus en plus petits et effacés, chacun
  avec son numéro. Le tag n'est plus affiché sur l'accueil (il reste dans la barre du bas des
  pages). Pas de flèches : c'est le potard PRESETS qui fait défiler.

### Changer de preset depuis une autre page

<img src="img/09-popup-preset.png" width="360" alt="Page LFO assombrie et floutée, pop-up : 042 ACID HI, { 043 SHRIEK }, 044 STRIDENT">

Tourner **PRESETS** sur une page change le son tout de suite, et la page reste affichée. Un
pop-up montre le preset choisi entre accolades, avec le précédent et le suivant, pendant 1 s ;
derrière, la page est assombrie et floutée.

## 1. OSC — l'oscillateur

**Bouton SEL** (1er appui).

<img src="img/01-osc.png" width="360" alt="Page OSC : forme d'onde en dent de scie, choix SAW SQR FM NOISE, potards WAVE PITCH FINE SCOOP">

| Potard | Réglage |
|---|---|
| KNOB 1 | **WAVE** : forme d'onde (SAW, SQR, FM, NOISE, MASK) |
| KNOB 2 | **PITCH** : hauteur, en demi-tons |
| KNOB 3 | **FINE** : accord fin |
| KNOB 4 | **SCOOP** : la note part plus bas et remonte |

Avec SELECT + ALGO, deux réglages dont le nom et le sens suivent la forme d'onde :

| Forme d'onde | 1er réglage ALGO | 2e réglage ALGO |
|---|---|---|
| FM | **RATIO** : rapport du modulateur (0.5 … 13) | **INDEX** : brillance |
| MASK (synthèse bitmask, ajoutée le 2026-12-21) | **MASK** : n° du masque, 0 à 31 (0 à 15 : banque HACHÉE ; 16 à 31 : banque DOUCE) | **SCAN** : jusqu'où l'enveloppe du filtre fait monter le masque à l'attaque (0 à 15 masques) |
| SAW, SQR, NOISE | — | — |

Ce sont les mêmes octets du patch (RATIO et INDEX) : seuls le nom affiché et la plage changent. La capture
ci-dessus date d'avant MASK : la maquette est à mettre à jour (5e choix du carrousel ; dessin de l'onde MASK
à décider, par exemple la forme du masque en cours).

## 2. MOD — le mouvement de la hauteur

**Bouton SEL** (2e appui).

<img src="img/02-mod.png" width="360" alt="Page MOD : courbe de hauteur qui chute, choix DROP RISE SIREN RAND, potards TYPE AMOUNT SPEED SHAPE">

| Potard | Réglage |
|---|---|
| KNOB 1 | **TYPE** : OFF, DROP (chute, « laser »), RISE (montée), SIREN (oscillation), RAND (hasard), OPEN (le filtre s'ouvre au lieu de la hauteur), MORPH (onde MASK seulement : le masque va et vient, la note ne bouge pas) |
| KNOB 2 | **AMOUNT** : écart de hauteur, en demi-tons (avec MORPH : écart en masques, 127 = 15) |
| KNOB 3 | **SPEED** : vitesse du mouvement |
| KNOB 4 | **SHAPE** : forme de la courbe |

Avec SELECT + ALGO : **DELAY**, l'attente avant le mouvement (0 à ~3,8 s). À fond, **REL** : le
mouvement part quand on lâche la touche.

## 3. MIX — le mélange

**Bouton EDIT** (1er appui).

<img src="img/03-mix.png" width="360" alt="Page MIX : jauges OSC NOISE RING ROUGH">

| Potard | Réglage |
|---|---|
| KNOB 1 | **OSC** : niveau de l'oscillateur |
| KNOB 2 | **NOISE** : niveau du bruit |
| KNOB 3 | **RING** : modulation en anneau (son métallique, robotique) |
| KNOB 4 | **ROUGH** : rugosité (tremblement rapide, « qui vibre ») |

## 4. FILT — le filtre

**Bouton EDIT** (2e appui).

<img src="img/04-filt.png" width="360" alt="Page FILT : courbe d'un filtre passe-bas résonant, choix LP BP HP, potards CUTOFF RESO ENV DECAY">

| Potard | Réglage |
|---|---|
| KNOB 1 | **CUTOFF** : fréquence du filtre |
| KNOB 2 | **RESO** : résonance (le sifflement, le « squelch » acid) |
| KNOB 3 | **ENV** : ouverture du filtre à chaque note |
| KNOB 4 | **DECAY** : vitesse de refermeture |

Avec SELECT + ALGO :
- **TYPE** : **LP** passe-bas (acid), **BP** passe-bande (cri), **HP** passe-haut ;
- **ACCNT** : part de ENV qui dépend de la force de frappe (les accents) ;
- **ALGO** : la variante d'ACID (aucune, WOW, GROWL, VOWEL, CRUSH, SING, PING, WAH, COMB).

Le détail de chaque réglage est dans [`docs/sfx-structure.md`](../sfx-structure.md) § 3.

## 5. ENV — l'enveloppe du volume

**Bouton ENV.**

<img src="img/05-env.png" width="360" alt="Page ENV : courbe ADSR, potards ATTACK DECAY SUSTAIN RELEASE">

| Potard | Réglage |
|---|---|
| KNOB 1 | **ATTACK** : montée du son |
| KNOB 2 | **DECAY** : descente vers le niveau tenu |
| KNOB 3 | **SUSTAIN** : niveau tenu tant que la touche est enfoncée |
| KNOB 4 | **RELEASE** : extinction après le relâchement |

## 6. LFO — le mouvement lent

**Bouton LFO.**

<img src="img/06-lfo.png" width="360" alt="Page LFO : onde lente entre gauche et droite, choix PITCH FILT PAN, potards RATE DEPTH DEST WAVE">

| Potard | Réglage |
|---|---|
| KNOB 1 | **RATE** : vitesse |
| KNOB 2 | **DEPTH** : intensité |
| KNOB 3 | **DEST** : ce qui bouge : PITCH (hauteur), FILT (filtre), PAN (gauche ↔ droite) |
| KNOB 4 | **WAVE** : forme du mouvement |

## 7. FX — les effets

**Bouton FX.**

<img src="img/07-fx.png" width="360" alt="Page FX : chaîne DRIVE CRUSH DELAY REVERB">

| Potard | Réglage |
|---|---|
| KNOB 1 | **DRIVE** : saturation |
| KNOB 2 | **CRUSH** : son numérique abîmé (bitcrush) ; 0 = éteint |
| KNOB 3 | **DELAY** : écho |
| KNOB 4 | **REVERB** : réverbération |

Les effets s'enchaînent dans l'ordre affiché, de gauche à droite.

## 8. PRST — les réglages du preset

**Bouton GLO.**

<img src="img/08-prst.png" width="360" alt="Page PRST : nom du preset, placement des 8 voix entre L et R, choix MONO POLY, potards VOLUME MODE SPREAD TAG">

| Potard | Réglage |
|---|---|
| KNOB 1 | **VOLUME** : volume du preset |
| KNOB 2 | **MODE** : MONO (une note à la fois) ou POLY (plusieurs) |
| KNOB 3 | **SPREAD** : largeur stéréo, les voix réparties de gauche à droite |
| KNOB 4 | **TAG** : famille du preset (`#ACID`, `#CRI`, `#METAL`…) |

**SAVE** enregistre le preset.


---

## Séquenceur

Une boucle de notes sur **une seule piste** (celle de TOXIC), enregistrée au clavier puis rejouée
en boucle. Le moteur est celui de Felucca (`firmware/src/seq.c`) : rien à réécrire, seulement les
écrans et les boutons. Validé le 2026-12-21.

| Bouton | Effet |
|---|---|
| **SEQ** | 1er appui : page STEP ; 2e appui : page SEQ |
| **PLAY/STOP** | lance ou arrête la boucle |
| **REC** | **boucle lancée** : enregistrement en direct (REC LIVE) : on joue, chaque note est calée sur le pas le plus proche, une note tenue dure plusieurs pas, on peut rejouer par-dessus. **Boucle arrêtée** : enregistrement pas à pas (REC STEP) : chaque note va dans le pas marqué, puis le marqueur avance |

Les **LEDs des touches** servent de témoins, comme d'usine : allumée = une note sur ce pas,
clignotante = le pas joué.

En haut des deux pages, à droite : l'état de la boucle (**PLAY**, **STOP** ou **REC**) ; sur la
page STEP, 4 petits repères pour la page de 16 pas affichée parmi les 64.

### 9. STEP — les notes de la boucle

**Bouton SEQ** (1er appui).

<img src="img/10-seq-step.png" width="360" alt="Page STEP en lecture : grille de 16 pas, une barre par note, colonne claire sur le pas joué, tiret violet sous le pas 3, potards STEP NOTE LONG FLAG">

Une grille de **16 pas** (64 au plus, sur 4 pages), comme un « piano roll » :
- de gauche à droite, le temps ; de bas en haut, la hauteur de la note ;
- une barre longue = une note tenue sur plusieurs pas ; une barre plus épaisse = un accent ; un
  pointillé = un slide (glissé vers la note suivante) ;
- **colonne claire** = le pas qui joue (sa note passe en blanc) ;
- **tiret violet** sous un pas = le pas qu'on règle ou qu'on enregistre.

| Potard | Réglage |
|---|---|
| KNOB 1 | **STEP** : le pas à régler (déplace le tiret) |
| KNOB 2 | **NOTE** : sa note |
| KNOB 3 | **LONG** : sa durée, en pas |
| KNOB 4 | **FLAG** : `-`, ACC (accent), SLD (slide), A+S (les deux) |

Sert à **corriger une note** sans tout réenregistrer.

<img src="img/11-seq-step-rec.png" width="360" alt="Page STEP en enregistrement pas à pas : 7 pas remplis, tiret violet sous le pas 8, état REC">

En **REC STEP** (boucle arrêtée), on joue une note : elle s'écrit sur le pas marqué par le tiret,
puis le tiret passe au pas suivant.

### 10. SEQ — les réglages de la boucle

**Bouton SEQ** (2e appui).

<img src="img/12-seq-reglages.png" width="360" alt="Page SEQ : vue des 64 pas en 4 rangées de 16, les 32 premiers dans la boucle, potards BPM LEN SWING GATE">

En haut, **les 64 pas** en 4 rangées de 16 : case pleine = une note (violet vif) ou la suite d'une
note tenue (violet secondaire), case sombre = pas vide dans la boucle, case vide = hors de la
boucle.

| Potard | Réglage |
|---|---|
| KNOB 1 | **BPM** : tempo (40 à 240) |
| KNOB 2 | **LEN** : longueur de la boucle : **8, 16, 32 ou 64 pas** seulement (½, 1, 2 ou 4 mesures) |
| KNOB 3 | **SWING** : retarde un pas sur deux (rythme chaloupé) ; 0 % = droit |
| KNOB 4 | **GATE** : durée de chaque note dans son pas (court = notes sèches, long = notes liées) |

Un pas vaut toujours **une double croche (1/16)** : la division de Felucca (DIV) n'est pas proposée.
64 pas est le maximum de Felucca ; aller plus loin changerait le format des sauvegardes.

### Pop-up REC (proposition, pas encore validée)

<img src="img/13-popup-rec.png" width="360" alt="Pop-up REC LIVE sur la page STEP assombrie">

Quand on appuie sur REC : **REC LIVE**, **REC STEP** ou **REC OFF** pendant 1 s, comme le pop-up de
preset. La couleur de REC (rose de la charte, ou un rouge hors charte) reste à décider.

### Pas encore décidé

- La couleur de REC.
- Le geste pour **effacer la boucle** (il faut un geste impossible à faire par erreur en live).
- L'écran de l'**arpégiateur** (bouton ARP).
- Garder ou non ACC et SLD (FLAG).

---

*Captures générées depuis la maquette de conception (police Tiny5, couleurs de la
[charte graphique](../charte-graphique.md)).*
