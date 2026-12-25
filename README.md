# 34 algos pour le FM-1

[![Licence : GPL-3.0-only](https://img.shields.io/badge/licence-GPL--3.0--only-8A2BE2.svg)](LICENSE)

Un firmware libre pour le synthétiseur **M-VAVE FM-1**, pensé pour la tekno mentale : bruits aigus, métal, nappes instables et rythmes qui se
réécrivent tout seuls. On tourne le potard **ALGORITHM**, on change de machine à sons.

- **27 timbres** : acid, FM, bytebeat, vocodeur, chaos, cordes, peaux, nappes.
- **7 compositions** qui écrivent les notes : riffs, mélodies sombres, nuées stéréo, rythmes.
- **287 presets** : 279 propres à un algo, 8 communs à presque tous les timbres.
- **Un écran qui explique** : chaque algo a son animation et sa phrase.
- Séquenceur de 64 pas, arpégiateur, LFO, découpage rythmique, écho et réverbération.

### 🔊 [Écouter les 34 algos](https://jucy-dev.github.io/mon-firmware-fm1/)

### ⬇️ [Installer la version 1.0](https://jucy-dev.github.io/mon-firmware-fm1/webapp/installer/)

## Documentation

| | |
|---|---|
| [**Comment ça marche**](docs/comment-ca-marche.md) | les pages, et ce que chaque réglage fait au son |
| [Les 34 algos](docs/algos.md) | l'histoire de chacun, ses potards, un extrait |
| [Le moteur](docs/moteur.md) | la chaîne du son, étage par étage |
| [L'interface](docs/interface/README.md) | tous les boutons, gestes et écrans |

## Les algos

La page d'écoute lit les sons en ligne ; ici, 🔊 télécharge l'extrait.

### 27 timbres

**Classiques**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 01 | [**ACID**](docs/algos.md#01-acid) | Une scie ou un carré dans un filtre qui couine. | [🔊](docs/sons/01-acid.mp3?raw=true) |
| 02 | [**FM**](docs/algos.md#02-fm) | Une onde en fait vibrer une autre : du métal. | [🔊](docs/sons/02-fm.mp3?raw=true) |
| 03 | [**BITMASK**](docs/algos.md#03-bitmask) | Un sinus coupé en 16 tranches, chacune modifiée. | [🔊](docs/sons/03-bitmask.mp3?raw=true) |
| 04 | [**NOISE**](docs/algos.md#04-noise) | Du bruit blanc sculpté par le filtre. | [🔊](docs/sons/04-noise.mp3?raw=true) |

**Numériques**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 05 | [**LOGIC**](docs/algos.md#05-logic) | Deux ondes mélangées bit à bit : XOR, AND, OR. | [🔊](docs/sons/05-logic.mp3?raw=true) |
| 06 | [**WALSH**](docs/algos.md#06-walsh) | Une somme d'ondes carrées à deux valeurs. | [🔊](docs/sons/06-walsh.mp3?raw=true) |
| 07 | [**BYTEBEAT**](docs/algos.md#07-bytebeat) | Une formule de calcul jouée comme un son. | [🔊](docs/sons/07-bytebeat.mp3?raw=true) |
| 08 | [**FBAM**](docs/algos.md#08-fbam) | Une onde dont le volume se module lui-même. | [🔊](docs/sons/08-fbam.mp3?raw=true) |
| 09 | [**FEEDFM**](docs/algos.md#09-feedfm) | Une FM qui se module avec sa propre sortie. | [🔊](docs/sons/09-feedfm.mp3?raw=true) |

**Brillants**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 10 | [**MODFM**](docs/algos.md#10-modfm) | Une FM lisse : les harmoniques montent ensemble. | [🔊](docs/sons/10-modfm.mp3?raw=true) |
| 11 | [**DSF**](docs/algos.md#11-dsf) | Une infinité d'harmoniques en une seule formule. | [🔊](docs/sons/11-dsf.mp3?raw=true) |
| 12 | [**VPS**](docs/algos.md#12-vps) | Un cosinus dont on tord la lecture. | [🔊](docs/sons/12-vps.mp3?raw=true) |
| 13 | [**FOLD**](docs/algos.md#13-fold) | Une onde dont les sommets se replient. | [🔊](docs/sons/13-fold.mp3?raw=true) |
| 14 | [**TERRAIN**](docs/algos.md#14-terrain) | Un point tourne sur un relief : l'altitude sonne. | [🔊](docs/sons/14-terrain.mp3?raw=true) |
| 15 | [**ADDITIF**](docs/algos.md#15-additif) | 16 sinus empilés, qui dérivent peu à peu. | [🔊](docs/sons/15-additif.mp3?raw=true) |

**Voix**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 16 | [**VOSIM**](docs/algos.md#16-vosim) | Des petites bosses, puis du silence : un nez. | [🔊](docs/sons/16-vosim.mp3?raw=true) |
| 17 | [**CROISEE**](docs/algos.md#17-croisee) | Une voix invisible sculpte du vent ou du feu. | [🔊](docs/sons/17-croisee.mp3?raw=true) |

**Chaotiques**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 18 | [**GENDYN**](docs/algos.md#18-gendyn) | L'onde se redessine au hasard à chaque tour. | [🔊](docs/sons/18-gendyn.mp3?raw=true) |
| 19 | [**RUNGLER**](docs/algos.md#19-rungler) | Deux ondes se bousculent via 8 bits de mémoire. | [🔊](docs/sons/19-rungler.mp3?raw=true) |
| 20 | [**PULSAR**](docs/algos.md#20-pulsar) | Des grains espacés : du battement au drone. | [🔊](docs/sons/20-pulsar.mp3?raw=true) |

**Métal**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 21 | [**BANDES**](docs/algos.md#21-bandes) | Verre, barre ou bol : frappé ou frotté. | [🔊](docs/sons/21-bandes.mp3?raw=true) |
| 22 | [**KARPLUS**](docs/algos.md#22-karplus) | Une corde de bruit qui tourne en rond. | [🔊](docs/sons/22-karplus.mp3?raw=true) |
| 23 | [**MESH**](docs/algos.md#23-mesh) | Une vraie petite peau de 64 points. | [🔊](docs/sons/23-mesh.mp3?raw=true) |
| 24 | [**PHISEM**](docs/algos.md#24-phisem) | Des grains qui s'entrechoquent dans une coque. | [🔊](docs/sons/24-phisem.mp3?raw=true) |

**Nappes**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 25 | [**SUBHARM**](docs/algos.md#25-subharm) | La note divisée par 2, 3, 4 : un accord dessous. | [🔊](docs/sons/25-subharm.mp3?raw=true) |
| 26 | [**LORENZ**](docs/algos.md#26-lorenz) | Un papillon chaotique pilote toute la nappe. | [🔊](docs/sons/26-lorenz.mp3?raw=true) |
| 27 | [**LENIA**](docs/algos.md#27-lenia) | Des créatures floues règlent 8 harmoniques. | [🔊](docs/sons/27-lenia.mp3?raw=true) |

### 7 compositions

Elles choisissent les notes et jouent avec le timbre en cours.

**Mélodies**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 28 | [**MARKOV**](docs/algos.md#28-markov) | Il apprend un riff et le continue à sa façon. | [🔊](docs/sons/28-markov.mp3?raw=true) |
| 29 | [**PLANTES**](docs/algos.md#29-plantes) | Une phrase qui pousse comme une plante. | [🔊](docs/sons/29-plantes.mp3?raw=true) |
| 30 | [**MARCHE**](docs/algos.md#30-marche) | Une mélodie sombre qui rampe vers le grave. | [🔊](docs/sons/30-marche.mp3?raw=true) |
| 31 | [**NUEE**](docs/algos.md#31-nuee) | 6 oiseaux : leur vol donne note et panoramique. | [🔊](docs/sons/31-nuee.mp3?raw=true) |

**Rythmes**

| N° | Algo | En une phrase | MP3 |
|---|---|---|---|
| 32 | [**CELLULES**](docs/algos.md#32-cellules) | Une boucle de 16 pas qui se réécrit seule. | [🔊](docs/sons/32-cellules.mp3?raw=true) |
| 33 | [**EUCLIDE**](docs/algos.md#33-euclide) | Trois cercles de longueurs différentes. | [🔊](docs/sons/33-euclide.mp3?raw=true) |
| 34 | [**MORSE**](docs/algos.md#34-morse) | Un groove cassé qui ne se répète jamais. | [🔊](docs/sons/34-morse.mp3?raw=true) |

## La chaîne du son

Chaque timbre passe par la même chaîne. Un réglage à zéro laisse passer le son intact.

```mermaid
flowchart LR
  A([ALGO]) --> M[MIX<br>+ bruit] --> F[FILTRE] --> D[DRIVE<br>saturation] --> R[RING<br>métal] --> G[ROUGH<br>rugosité] --> V[VOLUME] --> P[GAUCHE<br>DROITE] --> S([SORTIE])
  P -.-> E[ÉCHO<br>RÉVERB] -.-> S
```

Certains algos ont leur propre circuit, placé avant cette chaîne ou branché dessus.

**FM** : l'enveloppe du filtre fait baisser la brillance de la FM. Le son s'assombrit en s'éteignant, comme un métal frappé.

```mermaid
flowchart LR
  O2[Onde 2] -->|INDEX| O1[Onde 1] --> C([MIX, FILTRE...])
  E{{Enveloppe<br>du filtre}} -.->|fait baisser INDEX| O2
```

**CROISEE** : une voix muette donne sa forme à une matière.

```mermaid
flowchart LR
  V[Voix cachée<br>ou o a é i] --> M8[8 filtres<br>mesurent] -.->|forme de la voix| I8[8 filtres<br>imposent]
  X[Vent, métal ou feu] --> I8 --> C([MIX, FILTRE...])
```

**RUNGLER** : deux ondes se dérèglent l'une l'autre, en boucle.

```mermaid
flowchart LR
  A[Onde 1] --> C([MIX, FILTRE...])
  A -->|haut ou bas ?| R[Mémoire<br>de 8 bits]
  B[Onde 2] -->|bat la mesure| R
  R -.->|change la hauteur| A
  R -.->|change la hauteur| B
```

**KARPLUS** : une corde, c'est du bruit qui tourne en rond.

```mermaid
flowchart LR
  N[Bruit] --> L[Boucle<br>longueur = la note] --> D[Adoucit] --> C([MIX, FILTRE...])
  D -->|à chaque tour| L
```

**LORENZ** : un papillon chaotique tient trois réglages à la fois.

```mermaid
flowchart LR
  S[5 scies] --> F[Filtre] --> C([MIX, FILTRE...]) --> R[RÉVERB]
  P{{Papillon<br>de Lorenz}} -.->|X : ouvre| F
  P -.->|Y : mélange| S
  P -.->|Z : agrandit la salle| R
```

**Les compositions** ne font pas de son : elles jouent du clavier à ta place.

```mermaid
flowchart LR
  K{{COMPOSITION}} -.->|notes| A([ALGO en cours]) --> C[Même chaîne] --> S([SORTIE])
  K -.->|NUEE : place chaque note| P[GAUCHE / DROITE] --- C
```

## Installation

**Version 1.0.** Il faut un FM-1, un câble USB qui transporte les données, et Chrome ou Edge sur un ordinateur.

1. Branche le FM-1 directement sur l'ordinateur et allume-le.
2. Ouvre l'[installeur](https://jucy-dev.github.io/mon-firmware-fm1/webapp/installer/), appuie sur **Installer** et autorise l'accès MIDI.
3. Laisse le câble branché jusqu'à « Terminé ». Le FM-1 redémarre sur **TOXIC**.

**Lancer l'installeur depuis son ordinateur** (il faut Python 3) :

```sh
git clone https://github.com/Jucy-Dev/mon-firmware-fm1.git
cd mon-firmware-fm1
python3 -m http.server 8010 -d docs
```

Puis ouvre <http://localhost:8010/webapp/installer/> dans Chrome ou Edge. Ouvrir le fichier HTML directement ne marche pas : le navigateur bloque le
chargement du firmware. **Ctrl + C** arrête le serveur.

**Sans navigateur**, en ligne de commande :

```sh
pip3 install mido python-rtmidi
python3 tools/fm1_install.py docs/firmware/toxic-1.0.fwsc
```

Maintenir **HOME** affiche la version installée. TOXIC ne reprend ni les sons ni les boucles d'un autre firmware : sauvegarde d'abord ce que tu veux
garder.

**Revenir au firmware officiel** : dans l'installeur, ouvre « Revenir au firmware officiel » et choisis le fichier `FM-1.fwsc` (V15 ou V16)
téléchargé chez [M-VAVE](https://www.m-vave.com/download).

C'est un firmware non officiel, sans garantie : tu l'installes à tes risques. Si une installation échoue et que le FM-1 ne démarre plus, il faut un
[FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) pour le réparer.

Pour compiler soi-même : [BUILDING.md](BUILDING.md).

## Crédits et licence

Ce firmware est un fork de [**Felucca**](https://github.com/hugelton/Felucca) de **Leo Kuroshita** (Hügelton Instruments), qui fournit le bas niveau, le
séquenceur et les effets. Il utilise aussi [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) et
[felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Felucca n'assure pas le support de ce fork.

Logiciel libre sous [GPL-3.0-only](LICENSE). Détails : [CREDITS.md](CREDITS.md) et [LICENSING.md](LICENSING.md).

M-VAVE et FM-1 sont des marques de leurs propriétaires. Ce projet n'est ni affilié à M-VAVE, ni approuvé par M-VAVE.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments, pour Felucca. Copyright (C) 2026 Julien Salies, pour les algos et le moteur.
