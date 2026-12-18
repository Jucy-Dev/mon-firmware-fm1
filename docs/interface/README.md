# Interface SFX — boutons et pages

Interface du firmware **SFX** (Psychollapse) pour le M-VAVE FM-1 : un seul instrument, le moteur
SFX, une banque de presets et 8 pages de réglages.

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
| **SCL** | [OSC](#1-osc--loscillateur) | [MOD](#2-mod--le-mouvement-de-la-hauteur) |
| **EDIT** | [MIX](#3-mix--le-mélange) | [FILT](#4-filt--le-filtre) |
| **ENV** | [ENV](#5-env--lenveloppe-du-volume) | — |
| **LFO** | [LFO](#6-lfo--le-mouvement-lent) | — |
| **FX** | [FX](#7-fx--les-effets) | — |
| **GLO** | [PRST](#8-prst--les-réglages-du-preset) | — |
| **SAVE** | enregistre le preset en cours | — |

Le FM-1 n'a pas de bouton « PRESET » : la page PRST passe par **GLO**.

### Potards

| Potard | Rôle |
|---|---|
| **KNOB 1 à 4** | les 4 réglages de la page affichée, de gauche à droite |
| **PRESETS** | change de preset (sur l'accueil : fait défiler la liste ; ailleurs : pop-up d'1 s) |
| **SELECT** | passe d'un réglage à l'autre (souligné en rose), puis à la page suivante |
| **ALGO** | modifie le réglage choisi par SELECT (interrupteurs, formes d'onde…) |

Les onglets en haut de chaque page montrent les 8 pages ; l'onglet actif est en grand, souligné
en rose. En bas : le preset en cours et le numéro de la page (`4/8`).

---

## Accueil

**Bouton HOME.**

<img src="img/00-accueil.png" width="360" alt="Accueil : Psychollapse, spectre, carrousel des presets 040 ACID à 044 SHRIEK, 042 ACID HI au centre">

- En haut : **Psychollapse** et le tempo.
- Le **spectre** du son en cours.
- Le **carrousel des presets** : tourner **PRESETS** fait défiler les noms de haut en bas. Le
  preset en cours est au centre, en grand, entre accolades violettes, son numéro devant son
  nom. Deux presets au-dessus et deux en dessous, de plus en plus petits et effacés, chacun
  avec son numéro. Le tag n'est plus affiché sur l'accueil (il reste dans la barre du bas des
  pages). Pas de flèches : c'est le potard PRESETS qui fait défiler.

### Changer de preset depuis une autre page

<img src="img/09-popup-preset.png" width="360" alt="Page LFO assombrie et floutée, pop-up : 042 ACID HI, { 043 SCREAM }, 044 SHRIEK">

Tourner **PRESETS** sur une page change le son tout de suite, et la page reste affichée. Un
pop-up montre le preset choisi entre accolades, avec le précédent et le suivant, pendant 1 s ;
derrière, la page est assombrie et floutée.

## 1. OSC — l'oscillateur

**Bouton SCL** (1er appui).

<img src="img/01-osc.png" width="360" alt="Page OSC : forme d'onde en dent de scie, choix SAW SQR FM NOISE, potards WAVE PITCH FINE SCOOP">

| Potard | Réglage |
|---|---|
| KNOB 1 | **WAVE** : forme d'onde (SAW, SQR, FM, NOISE) |
| KNOB 2 | **PITCH** : hauteur, en demi-tons |
| KNOB 3 | **FINE** : accord fin |
| KNOB 4 | **SCOOP** : la note part plus bas et remonte |

## 2. MOD — le mouvement de la hauteur

**Bouton SCL** (2e appui).

<img src="img/02-mod.png" width="360" alt="Page MOD : courbe de hauteur qui chute, choix DROP RISE SIREN RAND, potards TYPE AMOUNT SPEED SHAPE">

| Potard | Réglage |
|---|---|
| KNOB 1 | **TYPE** : DROP (chute, « laser »), RISE (montée), SIREN (oscillation), RAND (hasard) |
| KNOB 2 | **AMOUNT** : écart de hauteur, en demi-tons |
| KNOB 3 | **SPEED** : vitesse du mouvement |
| KNOB 4 | **SHAPE** : forme de la courbe |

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

Type de filtre (avec SELECT + ALGO) : **LP** passe-bas, **BP** passe-bande, **HP** passe-haut.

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

*Captures générées depuis la maquette de conception (police Tiny5, couleurs de la
[charte graphique](../charte-graphique.md)).*
