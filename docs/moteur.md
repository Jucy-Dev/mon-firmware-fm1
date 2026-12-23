# Structure du moteur TOXIC (ex-SFX)

> Le moteur s'appelle **TOXIC** depuis le 2026-12-18 (nom affiché). Le fichier `eng_sfx.c`, le prototype
> `proto/sfx_*` et les noms internes `sfx_` gardent l'ancien nom.

> **État au 2026-12-22, en bref** : moteur codé dans `firmware/src/eng_sfx.c`, **banque validée de 193
> presets** (34 réglés à l'écoute + 159 générés puis triés), 5 formes d'onde (SAW, SQR, FM, NOISE, MASK),
> 7 types de MOD (OFF, DROP, RISE, SIREN, RAND, OPEN, MORPH). Interface décidée (`docs/interface/README.md`).
> **Pas encore branché dans le firmware** ni compilé pour le FM-1 : CPU et place en flash mesurés sur le Mac
> seulement (§ 7). Les paragraphes suivants retracent les étapes.

> **Structure validée, et codée le 2026-12-18** dans `firmware/src/eng_sfx.c` (la spécification est reprise
> en tête du fichier). Prototype : `proto/sfx_run.sh`. Pas encore branché dans le firmware.
> CRI, ACID HI et tous les anciens presets sonnent à l'octet près comme avant, sauf BELL et METAL (FM sans
> feedback, voulu). Ordre des réglages EDIT retenu : E0..E3 = CUT RESO ENV DECAY (les potards HOME de
> Felucca), E4..E7 = SCOOP ROUGH AMNT SPEED. `docs/interface/README.md` reprend ces réglages (mis à jour le 2026-12-21).
>
> **Tri des sons du 2026-12-21** (7 tours d'écoute, `proto/ecoute.py`) : **29 presets, première version
> validée**, tous gardés. Retirés : SALE, SCREAM, BANSHEE. Retouchés puis gardés : METAL, SEC, VOWEL, CRUSH,
> PING, WAH. Ajoutés : WAH UP, WAH OPEN, REL UP, REL CRI, REL ZAP, REL OPEN, avec deux réglages de MOD (DELAY,
> OPEN). Le détail par type de son est au § 2.
>
> **Synthèse bitmask du 2026-12-21** (4 tours d'écoute) : une 5e forme d'onde, **MASK**, et un 6e type de MOD,
> **MORPH**. 5 presets gardés : BITS, SCAN, DRIFT, VELVET, SHARDS (**34 presets** en tout) ; essayés puis
> retirés : BIT ACID, BIT CRI, GLITCH, BITS HAUT. Les 29 presets d'avant sonnent à l'octet près comme avant.
> Détail au § 2, H ; coût CPU au § 7.
>
> **Banque complétée à 200 presets le 2026-12-21, puis triée** : 166 presets **générés** (`proto/sfx_gen.c`), des variations
> « aléatoires guidées » des 34 validés, famille par famille (A 22, B 25, C 20, D 20, E 22, F 15, G 17, H 25).
> Chacun a passé des contrôles automatiques : il sonne, ne sature pas, garde un niveau et une brillance dans ceux
> des presets validés, ne coûte pas plus de CPU que le preset validé le plus cher, et reste assez différent des
> autres (empreinte spectrale). Ils sont rangés après les validés, entre les repères « presets générés » de
> `eng_sfx.c` (`proto/sfx_gen_insert.py` les y recopie, et refuse maintenant d'écraser un bloc trié).
> **Tri du 2026-12-21** : 146 gardés tels quels, 7 retirés (WAIL, STRIX, CALL, SOUR, RADAR, KLAXON, FUZZ),
> 13 retouchés à la main d'après les remarques (COBALT, TITAN, CYMBAL, RAZOR, CORRODE, FIZZ, GRIND, PLINK, TING,
> BOING, WIND, SPRAY, SHAKER), réécoutés et tous gardés. **Banque validée : 193 presets.** Taille estimée : ~50 o par preset, ~10 Kio
> de flash (non mesurée).

Objectif : remplacer les 13 « modes » de SFX par **un synthé à structure fixe**, qui correspond
aux 8 pages de l'interface (OSC, MOD, MIX, FILT, ENV, LFO, FX, PRST ; plus SLICE et ARP, réglages de la
piste de Felucca, décidés le 2026-12-21). Chaque page a 4 potards
(KNOB 1 à 4) et parfois des **réglages ALGO** : on les choisit avec SELECT et on les change avec
ALGO (formes d'onde, type de filtre…).

## 1. Comment on range plus de 8 réglages (repris de FMini)

FMini (`eng_fmini.c`) fait la même chose. Nous en reprenons le principe, avec notre propre code :

| Où | Quoi | Exemple |
|---|---|---|
| **EDIT P_E0..P_E7** (8 valeurs) | les réglages les plus joués, reliés aussi au MIDI et à la matrice de modulation | CUTOFF, RESO, ENV… |
| **Patch SFX** (~24 octets par piste) | tout le reste du son | WAVE, PITCH, type de filtre, MOD… |
| **Réglages de Felucca** déjà existants | enveloppe de volume, LFO, effets, volume, pan | P_ATK..P_REL, P_LRATE, P_DLY… |

**Comment le patch passe de l'interface au son** (temps réel) :
- la boucle principale écrit le patch, puis augmente un compteur ;
- au début de chaque bloc de 32 échantillons, l'interruption audio voit que le compteur a changé et
  recopie le patch ;
- il n'y a ni verrou ni attente, et le rendu lit toujours un patch complet.

<img src="img/sfx/04-patch-ui-audio.svg" width="720" alt="La boucle principale écrit le patch et augmente un compteur ; l'interruption audio copie le patch quand le compteur a changé, puis calcule le son">

## 2. La chaîne d'une voix (dans cet ordre)

Une **voix** = une note jouée : le FM-1 peut jouer jusqu'à 8 notes en même temps, et chacune passe
par sa propre copie de cette chaîne.

<img src="img/sfx/01-chaine-voix.svg" width="720" alt="Chaîne d'une voix : OSC, MIX, FILTRE, DRIVE, RING, ROUGH, AMPLI ; en dessous, MOD agit sur la hauteur de l'OSC, l'enveloppe du filtre sur le FILTRE, l'enveloppe de volume sur l'AMPLI">

Deux sortes de blocs :
- **le son** (cadres pleins) passe d'un étage à l'autre, de gauche à droite ;
- **les commandes** (pointillés) ne font pas de son : elles font bouger un étage. Elles repartent
  toutes à chaque note.

**L'enveloppe du filtre agit bien avant l'enveloppe de volume** : elle commande le FILTRE, qui est au
milieu de la chaîne, et l'enveloppe de volume commande l'AMPLI, tout au bout. Les deux démarrent en
même temps, à la touche enfoncée :

<img src="img/sfx/03-enveloppes.svg" width="720" alt="Les deux enveloppes d'une note : celle du filtre s'ouvre d'un coup et se referme vite ; celle du volume suit attaque, décroissance, tenue, puis extinction après la touche relâchée">

Après les voix, la **piste** (réglages déjà présents dans Felucca) :

<img src="img/sfx/02-chaine-partie.svg" width="720" alt="Après les voix : INSERT CRUSH, PAN / SPREAD, puis le son direct vers la sortie ; DELAY et REVERB en envois parallèles qui reviennent s'ajouter à la sortie">

DELAY et REVERB ne sont pas « à la suite » : ce sont des **envois** en parallèle (c'est le
fonctionnement de Felucca, `fx.c`).

Pourquoi cet ordre :
- **Le filtre est avant la saturation.** La crête de résonance est poussée dans la saturation, et
  c'est elle qui fait le « squelch » acid et le côté strident. C'est déjà l'ordre d'ACID et de SCRCH.
  Dans l'autre sens, le filtre adoucirait la distorsion.
- **RING vient après DRIVE.** On multiplie un signal déjà riche en harmoniques, ce qui donne un son
  plus métallique. C'est l'ordre de la variante RING actuelle.
- **ROUGH vient après DRIVE.** Le tremblement d'amplitude doit rester audible et ne pas être écrasé
  par la saturation. C'est l'ordre de SCRCH, nécessaire pour que **CRI ne change pas**.

### Ordre fixe, et rôle du potard ALGO

- **L'ordre est fixe dans cette première version.** Pour un instrument de live, c'est plus simple :
  le même réglage donne toujours le même effet.
- **Le potard ALGO n'est pas lié à l'ordre.** Son nom vient de l'usine (les « algorithmes » FM du
  firmware d'origine). Dans notre interface (charte, § 3), il **modifie le réglage choisi par
  SELECT** : forme d'onde, type de filtre, ACCNT…
- **Un ordre réglable reste possible plus tard**, sans toucher CRI ni ACID HI. Il suffirait d'un
  réglage ROUTE (un octet du patch : l'octet libre sert maintenant à DELAY, il faudrait agrandir le patch),
  avec quelques ordres prédéfinis, par exemple « DRIVE avant le
  filtre » (son plus rond) ou « RING avant le filtre » (le filtre adoucit le métal). Le coût CPU est
  quasi nul : l'ordre se choisit une fois par bloc, pas à chaque échantillon. L'ordre actuel serait
  l'ordre par défaut.

### La chaîne, type de son par type de son

**Il n'y a qu'un moteur, TOXIC, et une seule chaîne.** Ce qui distingue les sons, c'est :
- **quatre choix** qui orientent la chaîne : la forme d'onde (WAVE), le type de filtre (TYPE), la
  variante d'ACID (ALGO, en LP seulement) et le mouvement (MOD) ;
- **les réglages** de chaque étage.

Le tableau suivant résume ce que chaque type de son fait de la chaîne. Les sections A à H détaillent
ensuite chaque famille : **un schéma de son chemin dans la chaîne** (les étages entre parenthèses ne servent
qu'à certains presets), puis les réglages de ses presets validés à l'écoute, dans l'ordre de la chaîne.
Les 159 presets générés (`proto/sfx_gen.c`, triés le 2026-12-21) sont des variations de ces presets, rangées
dans la même famille : ils suivent le même chemin, avec d'autres réglages (leurs valeurs : `eng_sfx.c`).

| Type de son | OSC | FILTRE | Étages en plus, ou changés | Commande principale |
|---|---|---|---|---|
| A. FM | FM 2 opérateurs | LP grand ouvert (transparent) | — | l'enveloppe du filtre fait descendre l'**indice FM** |
| B. Cris | SAW | **BP** (passe-bande) | — | l'enveloppe du filtre **monte jusqu'à** CUT puis redescend |
| C. Acid | SAW ou SQR | **LP** 24 dB résonant | — | l'enveloppe du filtre part de CUT et s'ouvre au-dessus |
| D. Variantes d'ACID | SAW ou SQR | LP + la variante | selon la variante (voir D) | comme C |
| E. FX de hauteur | SAW ou SQR | LP ou HP | — | **MOD** fait bouger la note |
| F. Bruit | NOISE | **HP** (passe-haut) | — | le filtre monte à chaque note |
| G. Sweeps | SQR ou SAW | LP (WAH ou ACID) | — | **MOD avec DELAY** : le sweep arrive plus tard, ou au lâcher |
| H. Bitmask | **MASK** | LP sombre, sans résonance | anti-DC dans l'OSC | le **masque** bouge : avec l'enveloppe du filtre (SCAN) ou en va-et-vient (MOD MORPH) |

**Comment lire les tableaux.** Les potards vont de 0 à 127.
- **Hauteur** : PITCH avance par pas d'environ 1/3 de demi-ton, en demi-tons entiers. 64 = 0,
  76 = +4 demi-tons, 96 = +12 (une octave), 52 = −4.
- **Filtre** : CUT, RESO et ENV sont donnés tels quels.
- **DECAY** (refermeture du filtre) est donné en temps : c'est la constante de temps de la
  décroissance.
- **DRIVE** est donné en gain (×1 à ×17).
- **Volume** : A, D, S, R sont les réglages ATTACK, DECAY, SUSTAIN et RELEASE de Felucca.
- **Les étages réglés à 0 sont sautés** : ils ne coûtent rien et ne touchent pas le son.
  C'est le cas de NOISE, RING, ROUGH, SCOOP et MOD.
- **Toutes les voix sont POLY**, sauf celles marquées MONO.

#### A. FM : BELL, METAL (+ 22 générés)

```
OSC FM (porteuse + modulateur à RATIO × la note) → FILTRE LP ouvert → DRIVE → (RING) → (ROUGH) → AMPLI
                 ^ indice FM = INDEX, qui descend avec l'enveloppe du filtre (ENV, DECAY) et suit la vélocité (ACCNT)
```

L'oscillateur fait tout le timbre : deux sinusoïdes, l'une modulant l'autre. Le rapport (RATIO) dit si
le son est harmonique (cloche) ou non (métal), l'indice dit s'il est brillant. Le filtre LP est ouvert
à fond, sans résonance : il ne colore pas. L'enveloppe du filtre ne fait donc pas bouger le filtre :
elle fait **baisser l'indice**, si bien que le son s'éteint en s'assombrissant, comme un métal frappé.

| Preset | OSC | MIX | FILTRE (env. → indice) | DRIVE | Volume A D S R | Le son |
|---|---|---|---|---|---|---|
| BELL | FM, RATIO 3.5, INDEX 78 | — | ENV 127, DECAY ~730 ms, ACCNT 60 | ×4 | 0 110 0 105 | cloche claire qui s'éteint lentement |
| METAL | FM, RATIO 1.41, INDEX 110, PITCH −4 | RING 70, ROUGH 20 | ENV 60, DECAY ~370 ms, ACCNT 30 | ×8,5 | 0 100 0 90 | tôle frappée, inharmonique, plus grave et plus longue |

#### B. Cris (filtre BP) : CRI, SHRIEK, STRIDENT, SEC (+ 22 générés)

```
OSC SAW ─(SCOOP)→ FILTRE BP résonant → DRIVE → (RING) → ROUGH → AMPLI
                   ^ l'enveloppe MONTE en ~6 ms jusqu'à CUT, puis redescend de ENV
```

Le filtre passe-bande ne garde qu'une bande étroite autour de sa fréquence, plus un quart de
passe-bas pour le corps. Très résonant, c'est cette crête qui crie. À chaque note, le filtre **monte
jusqu'à CUT** en ~6 ms puis redescend (ENV dit de combien, DECAY à quelle vitesse) : c'est le
« ouaiii » du cri. La saturation (DRIVE) écrase la crête. ROUGH ajoute un tremblement à ~70 Hz,
celui d'une gorge qui force. SCOOP fait partir la note plus bas et remonter en ~25 ms.

ACCNT et ALGO sont sans effet en BP : la vélocité est déjà dans le calcul du cri.

| Preset | OSC | MOD | MIX | FILTRE BP : CUT RESO ENV DECAY | DRIVE | Volume A D S R | Le son |
|---|---|---|---|---|---|---|---|
| CRI | SAW, SCOOP 95 | — | ROUGH 127 | 90 110 90, ~256 ms | ×11 | 0 40 70 45 (tenu) | **la référence du cri**, tenu, très rugueux |
| SHRIEK | SAW, SCOOP 20 | — | ROUGH 50 | 100 120 50, ~37 ms | ×14,75 | 0 26 0 12 | court et aigu, peu rugueux |
| STRIDENT | SAW, SCOOP 45 | — | ROUGH 90 | 104 127 70, ~93 ms | ×11 | 0 34 0 16 | le plus résonant |
| SEC | SAW, PITCH +4, SCOOP 20 | — | RING 40, ROUGH 40 | 100 110 60, ~6 ms | ×14,75 | 0 10 0 4 | coup très court et métallique, sans réverbe |

#### C. Acid (filtre LP) : ACID, ACID SQR, ACID HI, RING (+ 19 générés)

```
OSC SAW/SQR ─(SCOOP)→ (MIX + bruit) → FILTRE LP 24 dB (1er étage résonant + 2e sans résonance) → DRIVE → (RING) → (ROUGH) → AMPLI
               ^ l'enveloppe SAUTE à 1 à chaque note et retombe : le filtre part de CUT et s'ouvre au-dessus
```

Le filtre de la TB-303 revu en numérique : un passe-bas raide et résonant qui s'ouvre d'un coup à
chaque note (« ouin »), puis se referme en DECAY. ENV dit de combien il s'ouvre, ACCNT quelle part
de cette ouverture dépend de la vélocité : les notes jouées fort s'ouvrent plus, ce sont les
accents. La saturation après le filtre donne le « squelch ». RING (un potard du MIX, plus une
variante) multiplie le son par une sinusoïde à 1,5 × la note : métallique.

| Preset | OSC | MIX | FILTRE LP : CUT RESO ENV DECAY, ACCNT | DRIVE | Volume A D S R | Le son |
|---|---|---|---|---|---|---|
| ACID | SAW | — | 70 120 90, ~74 ms, 80 | ×8,5 | 0 40 90 6 | acid classique |
| ACID SQR | SQR | — | 74 122 100, ~57 ms, 80 | ×12,25 | 0 40 90 6 | acid creux (carré) |
| ACID HI | SAW | — | 90 127 70, ~30 ms, 90 | ×14,75 | 0 30 80 5 | **la référence du « cri » acid** : aigu, résonance à fond |
| RING | SAW | RING 127 | comme ACID HI | ×14,75 | comme ACID HI | ACID HI métallique |

#### D. Les variantes d'ACID (ALGO, en LP) : WOW, GROWL, VOWEL, CRUSH, SING, PING, WAH, COMB (+ 20 générés)

Une variante change **l'intérieur** de l'étage FILTRE, et parfois ce qui suit. L'ordre général reste
celui de la chaîne. Le **filtre doux** est un passe-bas sans résonance vers 8 kHz, placé après
DRIVE : il enlève le grésillement de la saturation. Le chemin de chaque variante, comparé à celui d'ACID
(C) ; ce qui change est en MAJUSCULES entre crochets :

```
ACID    OSC → FILTRE LP (résonant + sans résonance) → DRIVE → AMPLI

WOW     OSC → FILTRE LP ─────────────────────────────→ DRIVE → AMPLI
                 ^ [CHARGE DES ACCENTS] : une bosse ouvre le filtre en plus sur les notes fortes rapprochées

GROWL   OSC ─┬→ FILTRE LP ──────────────────────────→ DRIVE → AMPLI
             └→ [L'ONDE MODULE LA FRÉQUENCE DU 1er FILTRE], à la vitesse du son (« filter FM »)

VOWEL   OSC ─┬→ FILTRE LP ───────────────┬→ (+) → DRIVE → AMPLI
             └→ [3e FILTRE BP, +1 octave] ┘   deux crêtes en parallèle : une voyelle

CRUSH   OSC → FILTRE LP [FRÉQUENCE EN ESCALIER : 8 marches, relue tous les 3 blocs] → DRIVE → AMPLI

SING    OSC → FILTRE LP [ACCORDÉ SUR LE 3e HARMONIQUE] → DRIVE [÷ 2] → [FILTRE DOUX] → AMPLI

PING    OSC → FILTRE LP → DRIVE → [÷ 2 + RÉSONATEUR frappé à chaque note, +2 octaves] → [FILTRE DOUX] → AMPLI

WAH     OSC → FILTRE LP [L'ENVELOPPE MONTE en ~15 ms au lieu de sauter] → DRIVE [÷ 4] → [FILTRE DOUX] → AMPLI

COMB    OSC → FILTRE LP → [LIGNE À RETARD d'une période, rebouclée ×0,9 : une corde] → DRIVE [÷ 2] → [FILTRE DOUX] → AMPLI
```

RING (potard du MIX), NOISE et ROUGH peuvent s'ajouter à chacune, à leur place habituelle.

| Variante | Ce qui change dans la chaîne | Preset (réglages) | Le son |
|---|---|---|---|
| **WOW** | Une charge commune à la piste monte à chaque accent rapproché et ouvre le filtre en plus (le circuit d'accent de la 303). | WOW (comme ACID HI) | les accents s'enchaînent en ouvrant de plus en plus |
| **GROWL** | La fréquence du 1er filtre est modulée **par l'onde elle-même**, à la vitesse audio (« filter FM »). | GROWL (comme ACID HI) | grogne, rugueux |
| **VOWEL** | Un 3e filtre passe-bande résonant, une octave au-dessus, est ajouté **en parallèle** et bouge deux fois moins : deux crêtes, comme une voyelle. | VOWEL : SQR, CUT 60, RESO 110, ENV 100, DECAY ~290 ms, ACCNT 100, DRIVE ×11, volume 0 60 80 30 | « ouah-oh » qui parle |
| **CRUSH** | Le filtre bouge **en escalier** : 8 marches, relues tous les 3 blocs (~2,2 ms). | CRUSH : SQR + bruit 30, ROUGH 40, CUT 70, RESO 120, ENV 127, DECAY ~370 ms, DRIVE ×16,9 | numérique, cassé |
| **SING** | Le filtre résonant est accordé sur le **3e harmonique** de la note (pas sur CUT) ; DRIVE divisé par 2 ; + filtre doux. | SING (comme ACID HI) | chante une note au-dessus |
| **PING** | ACID à 50 %, puis après DRIVE un **résonateur** très étroit, 2 octaves au-dessus, frappé à chaque note ; + filtre doux. | PING : CUT 40, RESO 60, ENV 40, DECAY ~20 ms, DRIVE ×8,5, volume 0 30 0 10 | corps grave, « ting » au-dessus |
| **WAH** | L'enveloppe du filtre **monte** en ~15 ms au lieu de sauter, puis redescend 2 fois plus lentement ; DRIVE divisé par 4 ; + filtre doux. | WAH : SQR, CUT 50, RESO 100, ENV 127, DECAY ~910 ms, DRIVE ×4,4, volume 0 60 70 20 | « ouaaah », rond |
| **COMB** | Après le filtre, une **ligne à retard** d'une période de la note, rebouclée (gain 0,9) : une corde (Karplus-Strong) ; DRIVE divisé par 2 ; + filtre doux. | COMB (comme ACID HI) | corde métallique |

« Comme ACID HI » : SAW, CUT 90, RESO 127, ENV 70, DECAY ~30 ms, ACCNT 90, DRIVE 110, volume 0 30 80
5. Seule la variante change, et le gain de DRIVE quand la variante le divise.

#### E. FX de hauteur (MOD) : LASER, SIREN, BLIPS, RISER (+ 20 générés)

```
OSC (SAW, SQR ou FM) → (MIX + bruit) → FILTRE LP / HP → DRIVE → AMPLI
 ^ hauteur = note + MOD (DROP, SIREN, RAND, RISE), recalculée à chaque bloc de 32 échantillons
```

Ici, c'est **le mouvement de la note** qui fait le son. MOD repart à chaque note. AMNT donne l'écart
(48 demi-tons au maximum), SPEED la durée ou la vitesse, SHAPE la courbe : douce, droite ou brusque.
Pour SIREN, SHAPE donne la forme : sinus, triangle ou carré. Pour RAND, il va du glissé aux marches.

| Preset | OSC | MOD | MIX | FILTRE : TYPE CUT RESO ENV DECAY | DRIVE | Volume A D S R | Le son |
|---|---|---|---|---|---|---|---|
| LASER | SQR | **DROP** : part de +48 demi-tons (4 octaves) et tombe en ~134 ms, courbe douce | — | LP 100 70 40, ~42 ms | ×6 | 0 40 0 20 | « piou » |
| SIREN | SAW | **SIREN** : oscille entre la note et +12, ~4,2 Hz, sinus | — | LP 110 50 0 | ×4,75 | 10 60 110 40 | sirène d'alarme |
| BLIPS | SQR, PITCH +12 | **RAND** : une hauteur au hasard (0..24 demi-tons), ~17 fois par seconde, en marches | — | **HP** 70 60 60, ~42 ms | ×3,5 | 0 40 110 20 | bips de robot |
| RISER | SAW | **RISE** : monte de ~37 demi-tons (3 octaves) en ~2,1 s, droite | bruit 127, onde 90 | LP 60 90 0 | ×4,75 | 20 60 120 60 | montée avant un drop |

#### F. Bruit : HISS (+ 14 générés)

```
OSC NOISE (bruit blanc) → FILTRE HP résonant (ou LP, ou BP) → DRIVE → (ROUGH) → AMPLI
                                    ^ (MOD OPEN : le filtre monte lentement, WIND)
```

Sans oscillateur : du bruit blanc dans un passe-haut résonant, qui monte à chaque note (le son
s'amincit), plus un tremblement ROUGH. La note ne change que la fréquence du filtre, qui la suit à
moitié.

| Preset | MIX | FILTRE HP : CUT RESO ENV DECAY | DRIVE | Volume A D S R | Le son |
|---|---|---|---|---|---|
| HISS | ROUGH 60 | 96 100 60, ~20 ms | ×7,25 | 0 30 0 15 | souffle sifflant, court |

#### G. Sweeps : WAH UP, WAH OPEN, REL UP, REL CRI, REL ZAP, REL OPEN (+ 17 générés)

```
OSC SQR/SAW (+12) → FILTRE LP (WAH ou ACID) → DRIVE → (filtre doux en WAH) → AMPLI
 ^ RISE : la note monte d'une octave         ^ OPEN : le filtre s'ouvre (+48 unités, ~3,5 octaves)
   ... après DELAY (~1,4 s), ou au lâcher de la touche (DELAY à fond = REL)
```

C'est le son décrit le 2026-12-21 : une note criarde tenue, puis un sweep rapide vers plus aigu. Il
s'appuie sur MOD, avec deux réglages ajoutés ce jour-là :
- **DELAY** fait attendre MOD : de 0 à ~3,8 s après le début de la note, ou, à fond (**REL**),
  jusqu'au lâcher de la touche. La note tient alors pendant l'appui, et le sweep part au lâcher,
  pendant le relâchement du volume.
- **OPEN** est un type de MOD : c'est le filtre qui monte, pas la note.

Tous sont en MONO, une octave plus haut (PITCH 96).

**Notes répétées vite.** WAH UP et WAH OPEN ont été validés avec le **SLICER** de la piste (GATE,
motif 1 `x.x.x…`, 1/32, synchronisé sur le tempo). Les REL sont validés **sans** : le découpage
faisait « trop de vibration ». REL OPEN est gardé avec le découpage **complet** (DEPTH 100 %, un pas fermé =
silence) ou **léger** (DEPTH 40 %, un pas fermé baisse le son à 60 %). Le SLICER est un réglage de la piste,
pas du preset : un preset ne l'emporte pas avec lui. **Décidé le 2026-12-21** : il se règle à la main, sur
la page **SLICE** (FX, 2e appui) ; le format des presets ne change pas.

| Preset | Base | MOD | Quand | Durée du sweep | Volume A D S R | SLICER | État |
|---|---|---|---|---|---|---|---|
| WAH UP | WAH (SQR, CUT 70) | RISE +12 demi-tons, brusque | ~1,4 s après le début | ~134 ms | 0 60 90 10 | 1/32 | gardé |
| WAH OPEN | WAH (SQR, CUT 45) | OPEN +48 unités, brusque | ~1,4 s après le début | ~134 ms | 0 60 90 10 | 1/32 | gardé |
| REL UP | WAH (SQR, CUT 70) | RISE +12 demi-tons, brusque | **au lâcher** | ~40 ms | 0 60 90 50 | non | gardé : le plus rond |
| REL CRI | ACID HI (SAW, CUT 90, RESO 127, DRIVE ×14,75) | RISE +12 demi-tons, brusque | **au lâcher** | ~40 ms | 0 60 90 50 | non | gardé : strident |
| REL ZAP | comme REL CRI | RISE +12 demi-tons, brusque | **au lâcher** | ~10 ms (presque un saut) | 0 60 90 50 | non | gardé |
| REL OPEN | WAH (SQR, CUT 45) | OPEN +48 unités, brusque | **au lâcher** | ~134 ms | 0 60 90 50 | 1/32, complet **ou léger** | gardé (7e tour) ; sans découpage : retiré |

#### H. Bitmask (onde MASK) : BITS, SCAN, DRIFT, VELVET, SHARDS (+ 25 générés)

```
OSC MASK : sinusoïde en 16 tranches K F M R D → ANTI-DC → (MIX + bruit) → FILTRE LP → DRIVE → (RING) → AMPLI
   ^ masque = MASK + SCAN × enveloppe du filtre + MOD MORPH (va-et-vient) + LFO (SHAPE)
```

L'idée vient du **Kodamo MASK1 EX MK2** : une sinusoïde coupée en tranches, chaque tranche modifiée.
Kodamo ne publie pas son algorithme : les masques et le calcul sont à nous. Sur chaque période, les 16
tranches suivent un **masque** de 16 lettres :
- **K** garde la sinusoïde, **F** l'inverse, **M** coupe la tranche (silence) ;
- **R** répète la tranche précédente, **D** joue deux tranches de sinusoïde en accéléré.

Il y a **32 masques, en deux banques** (tableau `SFX_MASKS[]` de `eng_sfx.c`) :
- **HACHÉE** (0 à 15) : du sinus pur au plus haché, pour les bruitages. Plusieurs masques n'ont pas de
  fondamentale (1, 3, 6, 7, 9, 12) : ils sonnent une octave plus haut. Quand le masque bouge dans cette
  banque, la hauteur perçue peut donc sauter. C'est ce qui gênait le premier DRIFT.
- **DOUCE** (16 à 31) : chaque masque garde sa fondamentale, et ne diffère du précédent que d'**une**
  tranche. La brillance monte régulièrement, du sinus pur (16) au masque 31. La chaîne a été trouvée par une
  recherche, une tranche changée à chaque pas, et ses harmoniques vérifiées par DFT.

Le masque peut bouger pendant la note. Sa position est fractionnaire : entre deux masques, on entend un
**fondu** des deux voisins, sans marche. Elle ne change qu'au début d'une période, et un balayage reste dans
la banque du masque de départ.
- **SCAN** (l'octet INDEX) : à l'attaque, le masque monte jusqu'à 15 masques au-dessus de MASK, puis
  redescend au rythme de l'enveloppe du filtre (ENV, DECAY).
- **MOD MORPH** : le masque va et vient entre MASK et AMNT masques au-dessus (127 = 15), à la vitesse SPEED,
  tant que la note est tenue. SHAPE donne la forme, comme pour SIREN.
- Le **LFO** de la piste (par SHAPE) le décale aussi.

**Anti-DC.** Un masque peut avoir une valeur moyenne : un tiers de la pleine échelle pour le demi-sinus.
L'enveloppe de volume en ferait un « toc » grave à chaque note. Une moyenne glissante (coupure ~14 Hz) est
retirée du signal ; elle part de la valeur moyenne du masque de départ (`SFX_MASK_DC[]`).

**Repliement.** Les sauts entre tranches sont adoucis par polyBLEP tant qu'une tranche dure plus d'un
échantillon, soit jusqu'à environ 2,7 kHz de fondamentale. Au-dessus, le son replie : voulu pour les sons très
aigus.

**La référence d'écoute** est une démo Kodamo (mode Slurred), mesurée le 2026-12-21. Son spectre est sombre :
presque rien au-dessus de 700 Hz, 2e harmonique ~15 dB sous la fondamentale, 3e ~20 dB, des accords dans le
médium-grave. VELVET en est le plus proche (1 à 3 dB par octave). Le **mode Slurred** lui-même (deux notes
liées qui glissent l'une vers l'autre, même en polyphonie) est un mode de jeu, pas un son : il n'est pas fait.
Il toucherait la gestion des voix (`voice.c`), pas le moteur.

| Preset | Masque | Mouvement | MIX | FILTRE LP : CUT RESO ENV DECAY | DRIVE | Volume A D S R | Le son |
|---|---|---|---|---|---|---|---|
| BITS | DOUCE 17 → ~22 | **MORPH** ~0,85 Hz, sinus | OSC 120, NOISE 10 | 85 0 0 | ×1,75 | 30 60 100 50 | flûte soufflée qui ondule |
| SCAN | HACHÉE 0 → ~6 | **MORPH** ~0,5 Hz, sinus | — | 110 0 0 | ×1,75 | 12 60 110 55 | orgue qui s'anime lentement |
| DRIFT | DOUCE 18 → 22, PITCH −12 | **MORPH** ~0,45 Hz, sinus | — | 72 0 0 | ×1,75 | 30 80 110 60 | nappe sombre qui bouge à peine |
| VELVET | DOUCE 19, PITCH −12 | **SCAN** 40 : ~+3 masques à l'attaque, retour en ~165 ms | — | 68 0 90, ~165 ms | ×1,75 | 4 70 100 45 | doux et sombre, le plus proche de la démo |
| SHARDS | HACHÉE 15 « éclats », PITCH +9 | — | RING 50 | 127 0 0 | ×6 | 0 25 0 10 | tintement métallique court |

Les réglages exacts de chaque preset sont dans `SFX_PRESETS[]` et `SFX_PATCHES[]` (`eng_sfx.c`), au
même rang. Le prototype en fait un WAV par preset : `proto/sfx_run.sh` → `build/proto/sfx/`.

## 3. Les réglages, page par page

Plage des potards : 0..127, sauf mention contraire. « E » = un des 8 réglages EDIT ; « patch » =
un octet du patch ; « Felucca » = un réglage existant de la piste.

### OSC (SEL, 1er appui)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **WAVE** | SAW, SQR, FM, NOISE, MASK | patch |
| K2 | **PITCH** | ±24 demi-tons (64 = 0) | patch |
| K3 | **FINE** | ±50 centièmes (64 = 0) | patch |
| K4 | **SCOOP** | la note part jusqu'à une octave plus bas et remonte en ~25 ms (celui de SCRCH) | E |
| ALGO | **RATIO** / **MASK** | FM : rapport du modulateur (0.5 … 13, les 16 valeurs de METAL) ; MASK : n° du masque, 0 à 31 (§ 2, H) | patch |
| ALGO | **INDEX** / **SCAN** | FM : brillance de la FM ; MASK : jusqu'où l'enveloppe du filtre fait monter le masque | patch |

Avec WAVE = FM (l'ancien METAL), **l'enveloppe du filtre (ENV, DECAY) fait aussi descendre
l'indice FM**. C'est la même idée qu'un filtre qui se referme : un son brillant au départ, qui
s'éteint. Le feedback FM (FDBK) est retiré. Le preset METAL (FDBK 20) changera donc un peu.

### MOD (SEL, 2e appui) : mouvement de la hauteur (ou du filtre avec OPEN, ou du masque avec MORPH)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **TYPE** | OFF, DROP (chute, « laser »), RISE (montée), SIREN (oscillation), RAND (hasard en rythme, « blips »), OPEN (comme RISE, mais c'est le filtre qui s'ouvre : AMOUNT 127 = ~3,5 octaves), MORPH (onde MASK seulement : le masque va et vient, AMOUNT 127 = 15 masques ; ajouté le 2026-12-21) | patch |
| K2 | **AMOUNT** | écart de hauteur, 0 .. 48 demi-tons | E |
| K3 | **SPEED** | durée de la chute ou de la montée, vitesse de la sirène ou du hasard | E |
| K4 | **SHAPE** | courbe : douce (exponentielle) → droite → brusque | patch |
| ALGO | **DELAY** | attente avant le mouvement, à chaque note : 0 (tout de suite) .. ~3,8 s (64 ≈ 1 s) ; **à fond = REL** : le mouvement part quand on **lâche** la touche (la note tient pendant l'appui). Ajouté le 2026-12-21 (WAH UP, WAH OPEN ; REL UP, REL CRI, REL ZAP, REL OPEN) | patch (l'ancien octet libre) |

Ce sont des modes de l'ancienne liste de `CLAUDE.md` (LASER, SIREN, BLIPS, RISER), qui deviennent
un simple mouvement de hauteur.

**Notes répétées vite** (WAH UP, WAH OPEN ; voir § 2, G) : ce n'est pas MOD, c'est le **SLICER** de la piste de Felucca
(GATE, motif 1 `x.x.x…`, 1/32), synchronisé sur le tempo, donc sur la boîte à rythmes par l'horloge MIDI.
C'est un réglage de la piste, pas du preset : il aura sa page, **SLICE** (FX, 2e appui), décidée le 2026-12-21.

### MIX (EDIT, 1er appui)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **OSC** | niveau de l'oscillateur | patch |
| K2 | **NOISE** | niveau du bruit blanc | patch |
| K3 | **RING** | part du signal multiplié par une sinusoïde à 1,5 × la note (0 = éteint) | patch |
| K4 | **ROUGH** | rugosité à ~70 Hz : tremblement + vibrato, un peu aléatoire (celle de SCRCH) | E |

### FILT (EDIT, 2e appui)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **CUTOFF** | fréquence du filtre (suit la note à 50 %) | E |
| K2 | **RESO** | résonance | E |
| K3 | **ENV** | combien l'enveloppe fait bouger le filtre à chaque note | E |
| K4 | **DECAY** | vitesse de refermeture (~1,5 ms .. ~0,75 s) | E |
| ALGO | **TYPE** | **LP** : passe-bas 24 dB, celui d'ACID. **BP** : passe-bande + ¼ passe-bas, celui de SCRCH (le cri). **HP** : passe-haut, nouveau, pour les sons fins et stridents | patch |
| ALGO | **ACCNT** | part de ENV qui dépend de la vélocité (les accents) | patch |
| ALGO | **ALGO** | la variante d’ACID : aucune, WOW, GROWL, VOWEL, CRUSH, SING, PING, WAH, COMB (voir § 5) | patch |

En **BP** (le cri), le filtre ne part pas de CUTOFF : il **monte jusqu'à** CUTOFF en ~6 ms puis
redescend. ENV dit de combien il redescend. C'est le comportement de SCRCH, qu'il faut garder pour
CRI. En **LP** (acid), il part de CUTOFF et s'ouvre au-dessus. Dans les deux cas, ENV règle
« combien le filtre bouge à chaque note ».

### ENV (bouton ENV) : enveloppe du volume
ATTACK, DECAY, SUSTAIN, RELEASE = **Felucca** (P_ATK..P_REL), sans changement.

### LFO (bouton LFO)
| | Réglage | Rangé dans |
|---|---|---|
| K1 | **RATE** | Felucca P_LRATE |
| K2 | **DEPTH** | Felucca : la profondeur vers la destination choisie (P_LD_PIT ou P_LD_FLT) |
| K3 | **DEST** | PITCH, FILT ou **PAN** (le PAN passe par la matrice de modulation : LFO → PAN, déjà dans Felucca) |
| K4 | **WAVE** | Felucca P_LWAVE : SIN, TRI, SAW, SQR, S&H |

Le **LFO sur le PAN** répond au point « gauche / droite » de `CLAUDE.md` : il existe déjà, sans
nouveau code audio.

### FX (bouton FX)
| | Réglage | Rangé dans |
|---|---|---|
| K1 | **DRIVE** | saturation **dans la voix**, juste après le filtre (celle d'ACID et de SCRCH) : E |
| K2 | **CRUSH** | insert CRUSH de Felucca (bits), 0 = insert éteint |
| K3 | **DELAY** | Felucca P_DLY |
| K4 | **REVERB** | Felucca P_REV |

### SLICE (FX, 2e appui) et ARP (bouton ARP) : réglages de la piste (décidés le 2026-12-21)
SLICE = le SLICER de Felucca (P_SLCR, P_SLPAT, P_SLRATE, P_SLDEPTH) ; ARP = l'arpégiateur de Felucca (P_AMODE,
P_ARATE, P_AOCT, P_AGATE). Ni l'un ni l'autre n'est dans le patch ni dans le preset. Détail :
`docs/interface/README.md` (7b, 11).

### PRST (bouton GLO)
VOLUME = P_LEVEL ; MODE = P_VOICE (MONO / POLY, aussi par les touches MONO et POLY) ; SPREAD = P_SPRD ; TAG = octet du patch.

**Les 8 réglages EDIT :** SCOOP, AMOUNT, SPEED, ROUGH, CUTOFF, RESO, ENV, DECAY. Ce sont ceux qu'on
tourne en jouant, ou qu'on veut piloter en MIDI. DRIVE, l'insert et les effets sont des réglages
de la piste de Felucca, ou du patch.

## 4. Ce qui ne doit pas changer

- **CRI** et **ACID HI** : même son **à l'octet près**. Pour le vérifier, je compare les WAV du
  prototype avant et après.
  - En BP et en LP, le calcul reprend exactement l'arithmétique actuelle de SCRCH et d'ACID.
  - Avec MOD sur OFF, NOISE 0, RING 0 et ALGO sur ACID (aucune variante), les étages ajoutés ne touchent pas le signal.
- Les autres presets sont **réécrits** dans la nouvelle structure. Ils peuvent changer un peu
  (METAL sans feedback, par exemple) : tu les écoutes avant validation.

## 5. Les variantes d'ACID

Ce sont des façons de calculer le son, ajoutées au calcul d'ACID ; ce que chacune change dans la chaîne
est au § 2, D. Chacune a un preset du même nom. Écoute du 2026-12-18 :
- **gardées** : WOW, GROWL, VOWEL, RING, CRUSH, SING, PING, WAH, COMB ;
- **retirée** : RATCH (le filtre redéclenché 3 fois par note).

Tri du 2026-12-21 : au départ, tous ces presets avaient les réglages d'ACID HI, et seul ALGO changeait.
CRUSH, PING et WAH « ressemblaient à tous les autres ». VOWEL, CRUSH, PING et WAH ont donc reçu leurs
propres réglages (§ 2, D), choisis pour faire entendre la variante. WOW, GROWL, SING et COMB gardent
ceux d'ACID HI.

Où elles vont :
- **RING** devient le potard RING du MIX ;
- les 8 autres sont les valeurs du réglage **ALGO** de la page FILT (nom choisi le 2026-12-18), plus
  ACID (aucune variante). Ne pas confondre avec le **potard** ALGO, qui change le réglage souligné.

Les variantes ont été mises au point sur le filtre LP (acid). **Avec BP ou HP, ALGO est sans effet** : c'est
ainsi que le moteur est codé (`sfx_render` ne lit la variante qu'en LP).

Afficher l'algo du preset à côté de son nom : **non pour la v1** (décidé le 2026-12-21, l'écran est déjà
chargé).

## 6. Vérification technique (skill « design-signal-processing-chain », adapté au FM-1)

- **Latence** : aucune en plus. Que des filtres IIR et des oscillateurs, sans « lookahead ». La
  latence reste celle du buffer de Felucca (~2,9 ms). Pas d'hôte, donc pas de PDC.
- **Repliement** : oscillateurs limités en bande (polyBLEP). La saturation replie un peu au-dessus
  de 22 kHz, **sans suréchantillonnage** : c'est trop cher ici, et le repliement a déjà été accepté
  pour ces sons agressifs (`CLAUDE.md`). Le bruit et la FM ne sont pas limités en bande : c'est voulu.
- **Niveaux (Q15)** : on garde les marges actuelles. Entrée du filtre / 8 en LP, / 2 en BP. États
  bornés à ±150 000. Sortie de `softclip` ≤ 32 767, crête de la voix ≤ `VOICE_FS`. Le bruit et le
  RING sont mélangés avant la saturation (bruit) ou bornés (RING : moitié sec, moitié multiplié).
- **Lissage** : les coefficients du filtre et les hauteurs sont recalculés une fois par bloc (32
  échantillons, 0,7 ms), comme aujourd'hui. Un potard qu'on tourne vite fait donc des marches de
  0,7 ms. On les lisse comme FMini (`fmini_sm` : une rampe sur les valeurs CUTOFF, RESO, ENV) si on
  entend du « zipper ».
- **Coût CPU et mémoire** : mesurés et calculés au § 7.
- **Sauvegarde** : rien pour l'instant. Presets en ROM. Le patch sera rangé plus tard comme chez
  FMini (dans la place du patch FM6 des projets et des presets, **sans changer le format**). **Accord de
  principe donné le 2026-12-21** ; le détail (où exactement, ce que devient une ancienne sauvegarde, la
  checklist des deux flashs) sera montré et validé avant d'écrire ce code (règles FLASH de `CLAUDE.md`).

## 7. Contrôle de cohérence (2026-12-18)

La proposition a été relue avec les 4 skills de décision (`choose-audio-dsp-architecture`,
`design-signal-processing-chain`, `implement-and-optimize-realtime-audio`, `budget-memory`),
adaptés au FM-1 comme le dit `CLAUDE.md`.

### Architecture : rien ne change
- Déjà fixé par le matériel et Felucca : sortie I2S par DMA, 44,1 kHz, blocs de 32 échantillons,
  entiers seulement (pas de dénormaux), interface `engine_t`.
- La structure ajoute un patch et des étages, mais pas de nouveau mécanisme. On reste dans le
  domaine temporel (oscillateurs, filtres IIR, une ligne à retard pour COMB), sans FFT dans le son.
- La seule FFT du projet est celle du **spectre de l'accueil**. Elle est calculée dans la boucle
  principale, sur le tampon `scope_buf` qui existe déjà, et non dans le rendu audio.

### Chaîne : trois précisions
- **OSC + BRUIT doit rester borné.** La somme pondérée par les niveaux du MIX est bornée avant le
  filtre, pour que l'entrée du filtre garde la marge actuelle (±32 768 avant le / 8 ou le / 2).
- **MOD et LFO ne font pas double emploi.**
  - MOD repart **à chaque note** et peut être très rapide : chute de « laser », sirène, blips.
  - Le LFO est **celui de la piste**, lent, et il continue d'une note à l'autre.
- **Bruit commun à la piste** (option, comme FMini `fmini_nbuf`) : un seul générateur de bruit
  par bloc pour toutes les voix, au lieu d'un par voix. C'est moins cher, et les voix font le même
  bruit, ce qui ne s'entend pas sur des bruitages. Le hasard propre à ROUGH (CRI) reste par voix,
  pour ne pas changer CRI.

### Temps réel : mesuré sur le Mac
Mesure : 8 notes tenues, instructions par échantillon comptées par le noyau macOS. C'est la même
unité que `tests/cpu_baseline.txt` et `ENG_VCOST`, mais seul le `render()` du moteur est compté.
Le banc d'essai est dans le dossier temporaire de la session.

| Mode actuel | Instructions / échantillon / voix |
|---|---|
| METAL (FM) | 37 |
| SCRCH (CRI) | 79 |
| ACID HI | 80 |
| WOW, CRUSH | 113 |
| GROWL, RING | 124 – 128 |
| SING, WAH, VOWEL | 139 – 145 |
| PING | 167 |
| COMB | 179 |
| *Pour comparer : le moteur le plus cher de Felucca (`ENG_VCOST`)* | *309* |

**Ce que la mesure apprend :**
- **Une boucle « à options » coûte cher même quand l'option est éteinte.** WOW n'ajoute presque
  rien par échantillon, mais coûte 113 contre 80 pour ACID. La raison : la boucle commune des
  variantes teste le mode **à chaque échantillon**.
- **Règle pour le nouveau moteur :**
  - le chemin est choisi **une fois par bloc** (type de filtre, ALGO, étages éteints) ;
  - chaque combinaison fréquente a sa propre boucle, sans test à l'intérieur ;
  - un étage réglé à 0 (NOISE, RING, ROUGH, MOD) est sauté, pas calculé « à zéro ».
- **Pire cas estimé** (FM + bruit + LP + DRIVE + RING + ROUGH + COMB, tout à fond) : environ 200
  à 230 instructions par voix. C'est sous le moteur le plus cher de Felucca (309). Il faudra le
  mesurer sur le vrai moteur avec `tests/regress.c`, puis mettre `ENG_VCOST` à jour.
- **Les cases d'état de la voix ne suffisent pas.** `voice_t` n'a que 3 phases et 8 cases, alors
  que tout allumé il faut environ 5 phases (onde, modulateur FM, RING, ROUGH, MOD) et une quinzaine
  de cases. Le reste va dans la mémoire de la piste (`sfx_part_t`, un tableau par voix), comme le
  filtre doux aujourd'hui.
- **Règles respectées** : pas d'allocation, pas d'attente, pas de produit 64 bits, pas de division
  par échantillon (seulement par bloc), sorties bornées.
- **Preuve du « même son »** : les WAV de CRI et d'ACID HI sont comparés octet par octet avant et
  après. Les sanitizers du prototype (débordements, accès hors tableau) doivent rester muets.

### Temps réel : l'onde MASK (2026-12-21)

Même banc que plus haut (8 notes tenues, instructions par échantillon et par voix comptées par macOS, seul
le `render()` compté), mais sur le moteur actuel, tous les presets, au do 4 et au do 7 :

| Presets | Instructions / échantillon / voix |
|---|---|
| ACID, ACID HI, CRI, REL CRI… (le plus simple) | 90 – 95 |
| BELL, LASER, RING, SIREN, BLIPS, HISS | 97 – 113 |
| METAL, VOWEL, CRUSH, WAH et ses dérivés, COMB, PING (les plus chers avant MASK) | 131 – 156 |
| **VELVET** | **146 – 175** |
| **SHARDS** | **148 – 167** |
| **SCAN, BITS** | **191 – 217** |
| **DRIFT** (le pire : fondu entre deux masques en continu, notes aiguës) | **183 – 235** |
| *Pour comparer : le moteur le plus cher de Felucca (`ENG_VCOST`)* | *309* |

**Ce que la mesure apprend :**
- MASK est l'onde la plus chère de TOXIC : jusqu'à **2,5 fois ACID HI**, et un peu au-dessus de
  l'estimation du « pire cas » de 2026-12-18 (200 à 230). Ça reste sous le moteur le plus cher de Felucca.
- Ce qui coûte : une lecture de sinus par échantillon et par masque, deux masques pendant un fondu
  (MORPH ou SCAN entre deux positions), et la correction polyBLEP aux bords des tranches.
- **Le risque sur le FM-1, ce sont les divisions.** `blep()` (dsp.c) divise près de chaque saut. La scie en
  fait 2 par période ; MASK en fait jusqu'à 32 par période et par masque, 64 pendant un fondu. Au do 6
  (1 047 Hz), c'est ~1,5 division par échantillon et par voix. Sur le Mac une division coûte peu ; sur le
  pi32v2, c'est une division matérielle de plusieurs cycles (`tests/target_budget.py` la compte pour 9
  instructions). La mesure du Mac sous-estime donc MASK.
- **À faire au branchement** : mesurer le pire cas sur la cible (8 voix de DRIFT dans l'aigu, avec
  `tests/regress.c` et `tests/target_budget.py`), puis régler `ENG_VCOST`. Si c'est trop cher, la piste la
  plus simple est de remplacer la division de `blep()` par une multiplication par un inverse calculé une
  fois par bloc (sans produit 64 bits) ; ensuite seulement, réduire le fondu.

### Mémoire

| Quoi | Où | Taille | Marge |
|---|---|---|---|
| État des variantes (`sfx_part_t` : WOW, filtre doux, lignes COMB) | `eng_mem`, POOL | 8 260 o mesurés | sur 12 888 par piste |
| `sfx_part_t` complet aujourd'hui (MASK compris : +32 o pour l'anti-DC) | `eng_mem`, POOL | 8 828 o mesurés (2026-12-21) | **reste ~4 Kio** par piste |
| Masques MASK (`SFX_MASKS[]`, `SFX_MASK_DC[]`) | flash (XIP) | 608 o | négligeable |
| + état des voix qui ne tient pas dans `voice_t` | `eng_mem`, POOL | ~400 o (estimé) | total ~8,7 Kio : **reste ~4,2 Kio** |
| Patch (copie UI + copie audio) | RAM | ~24 o × 2 × 4 pistes ≈ 200 o | négligeable sur 72 Kio |
| Spectre de l'accueil (FFT 256 points) | POOL | ~2,5 Kio | à vérifier au build |
| Banque de presets en ROM | flash (XIP) | ~200 × ~60 o ≈ 12 Kio | **non mesurée** |
| Police Tiny5 : une image 8 px, agrandie ×2 et ×3 au dessin | flash | < 1 Kio | — |

**Ce qui n'est pas vérifiable aujourd'hui : la place en flash.** La zone du programme fait
~568 Kio, mais ce Mac n'a ni Docker ni la toolchain JieLi : le firmware ne se construit pas ici.
Avant de coder l'interface (gros morceau de code), il faut installer l'environnement
(`./setup_mac.sh`, qui demande Docker Desktop), puis mesurer la marge au build. Retirer
l'interface de Felucca devrait libérer de la place, mais ce n'est pas mesuré.
