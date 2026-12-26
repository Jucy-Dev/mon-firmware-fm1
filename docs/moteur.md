# Le moteur

Un **algo** fabrique le son ([la liste](algos.md)), puis une **chaîne commune** le transforme. Code : `firmware/src/eng_sfx.c` pour la chaîne,
`firmware/src/algos/` pour les algos.

## 1. Vue d'ensemble

Le FM-1 joue jusqu'à 8 notes à la fois, moins avec les algos les plus lourds. Chacune passe par sa propre copie de la chaîne.

<img src="img/sfx/01-chaine-voix.svg" width="720" alt="Chaîne d'une voix : ALGO, MIX, FILTRE, DRIVE, RING, ROUGH, AMPLI ; MOD agit sur la hauteur, une enveloppe sur le filtre, une autre sur le volume">

Les cadres pleins portent le son. Les pointillés sont des **commandes** : elles font bouger un étage et repartent à chaque note.

Les notes sont ensuite additionnées, placées entre la gauche et la droite, puis envoyées vers les effets :

<img src="img/sfx/02-chaine-partie.svg" width="720" alt="CRUSH, PAN et SPREAD, puis la sortie ; DELAY et REVERB en parallèle">

## 2. La chaîne, étage par étage

| Étage | Rôle | Page |
|---|---|---|
| **ALGO** | fabrique le timbre | ALGO |
| **MIX** | ajoute du bruit blanc | MIX |
| **FILTRE** | garde les graves (LP), une bande étroite (BP) ou les aigus (HP) ; OFF laisse passer | FILT |
| **DRIVE** | sature | FX |
| **RING** | multiplie le son par une onde pure : métal | MIX |
| **ROUGH** | tremblement à environ 70 Hz : rugosité | MIX |
| **AMPLI** | donne sa durée à la note | ENV |

Pourquoi cet ordre :
- **le filtre avant la saturation** : son sifflement est écrasé par DRIVE, et c'est le son acid ;
- **RING après DRIVE** : plus le son est riche, plus il devient métallique ;
- **ROUGH à la fin** : le tremblement reste bien audible.

Un étage réglé à zéro est sauté : le son passe intact.

### Deux enveloppes

Celle du filtre règle la **brillance**, celle du volume règle la **durée**. Elles partent ensemble.

<img src="img/sfx/03-enveloppes.svg" width="720" alt="L'enveloppe du filtre s'ouvre d'un coup et se referme ; celle du volume suit attaque, décroissance, tenue et extinction">

En **LP**, le filtre s'ouvre d'un coup puis se referme : « ouin ». En **BP**, il monte vers CUTOFF puis redescend : « ouaiii ».

### Les 9 caractères du filtre LP

Le réglage **ALGO** de la page FILT change l'intérieur du filtre.

| Nom | Le son |
|---|---|
| **ACID** | le filtre acid classique |
| **WOW** | les accents rapprochés ouvrent de plus en plus |
| **GROWL** | grogne : l'onde fait bouger son propre filtre |
| **VOWEL** | parle : deux bosses, comme une voyelle |
| **CRUSH** | bouge par marches, numérique et cassé |
| **SING** | chante une note au-dessus |
| **PING** | ajoute un « ting » aigu à chaque note |
| **WAH** | s'ouvre en douceur, rond |
| **COMB** | ajoute une corde métallique |

## 3. Les algos au circuit particulier

Ils remplacent ou détournent une partie de la chaîne. Les autres entrent simplement au premier étage.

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

**BITMASK** : l'enveloppe du filtre fait défiler les masques.

```mermaid
flowchart LR
  S[Onde pure] --> M[Masque<br>16 tranches] --> C([MIX, FILTRE...])
  E{{Enveloppe du filtre}} -.->|SCAN| M
  L{{MOD MORPH, LFO}} -.->|va-et-vient| M
```

**FEEDFM** : la première onde se module elle-même, puis module la deuxième.

```mermaid
flowchart LR
  A[Onde 1] -->|INDICE| B[Onde 2] --> C([MIX, FILTRE...])
  A -->|RETRO| A
```

**LENIA** : des créatures vivent sur une grille et règlent 8 harmoniques.

```mermaid
flowchart LR
  G{{Grille vivante}} -.->|8 capteurs| H[8 harmoniques] --> C([MIX, FILTRE...])
```

**BANDES** : quatre résonances en parallèle, frappées ou frottées.

```mermaid
flowchart LR
  F[Coup ou archet] --> R1[Résonance 1] & R2[Résonance 2] & R3[Résonance 3] & R4[Résonance 4] --> C([MIX, FILTRE...])
```

**SUBHARM** : la note est divisée, pas multipliée. Six voix s'empilent vers le grave.

```mermaid
flowchart LR
  N([Note]) --> D1["÷ 1"] & D2["÷ 2"] & D3["÷ 3"] & D4["÷ 4"] & D5["÷ 5"] & D6["÷ 6"] --> A[Accord mineur] --> C([MIX, FILTRE...])
```
