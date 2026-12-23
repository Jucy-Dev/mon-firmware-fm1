# Le moteur TOXIC

> Un **algo de timbre** au choix ([`algos.md`](algos.md)), puis une **chaîne commune** à tous. Code : `firmware/src/eng_sfx.c` pour la chaîne,
> `firmware/src/algos/` pour les algos. Les noms internes gardent le préfixe `sfx_`.
>
> **État au 2026-12-23** : écrit et essayé sur le Mac (448 presets et 500 000 blocs de réglages au hasard, sans débordement). **Pas encore
> branché dans le firmware** ni compilé pour le FM-1 : la place en flash et le vrai coût CPU restent à mesurer.

## 1. Où sont rangés les réglages

| Où | Quoi | Exemple |
|---|---|---|
| **EDIT P_E0..P_E7** (8 valeurs) | les réglages les plus joués, reliés aussi au MIDI et à la matrice de modulation | CUTOFF, RESO, ENV, DECAY, SCOOP, ROUGH, AMOUNT, SPEED |
| **Patch** (`sfx_patch_t`, 24 octets par piste) | tout le reste du son | l'algo et ses potards A B C, PITCH, type de filtre, MOD... |
| **Réglages de Felucca** déjà existants | enveloppe de volume, LFO, effets, volume, pan | P_ATK..P_REL, P_LRATE, P_DLY... |

Le patch est passé de 16 à 24 octets le 2026-12-23 : `alg`, `a`, `b`, `c` (l'algo et ses potards), `mv`, `mv_to` (le balayage lent d'un potard) et
2 octets libres. Rien n'est encore sauvegardé, donc rien n'est cassé.

**Comment le patch passe de l'interface au son** (temps réel) :
- la boucle principale écrit le patch, puis augmente un compteur ;
- au début de chaque bloc de 32 échantillons, l'interruption audio voit que le compteur a changé et recopie le patch ;
- il n'y a ni verrou ni attente, et le rendu lit toujours un patch complet ;
- si l'algo a changé pendant que des notes sonnent, l'état des voix est remis à zéro une fois : un algo ne lit jamais la mémoire d'un autre.

<img src="img/sfx/04-patch-ui-audio.svg" width="720" alt="La boucle principale écrit le patch et augmente un compteur ; l'interruption audio copie le patch quand le compteur a changé, puis calcule le son">

## 2. La chaîne d'une voix (dans cet ordre)

**ALGO → MIX → FILTRE → DRIVE → RING → ROUGH → AMPLI.** Les schémas disent encore « OSC » pour le premier étage : c'est l'algo de timbre choisi.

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

**L'ordre est fixe** : pour un instrument de live, le même réglage donne toujours le même effet.

### Les 4 timbres classiques, type de son par type de son

ACID, FM, BITMASK et NOISE sont les ondes d'origine du moteur, avec 193 presets validés à l'écoute (2026-12-21). Ce qui les distingue :
- **quatre choix** qui orientent la chaîne : l'onde, le type de filtre (TYPE), la
  variante d'ACID (ALGO, en LP seulement) et le mouvement (MOD) ;
- **les réglages** de chaque étage.

Le tableau suivant résume ce que chaque type de son fait de la chaîne. Les sections A à H détaillent
ensuite chaque famille : **un schéma de son chemin dans la chaîne** (les étages entre parenthèses ne servent
qu'à certains presets), puis les réglages de ses presets validés à l'écoute, dans l'ordre de la chaîne.
Les 159 presets générés puis triés (2026-12-21) sont des variations de ces presets, rangées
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

Il y a **32 masques, en deux banques** (tableau `SFX_MASKS[]` de `algos/alg_bitmask.c`) :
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

Plage des potards : 0..127, sauf mention contraire. « E » = un des 8 réglages EDIT ; « patch » = un octet du patch ; « Felucca » = un réglage
existant de la piste. Les écrans sont dans [`interface/README.md`](interface/README.md).

### ALGO (SEL, 1er appui)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 à K3 | **A, B, C** | les 3 potards de l'algo : leur nom change avec lui ([`algos.md`](algos.md)) | patch (ACID et NOISE : CUTOFF, RESO, DRIVE ; FM : RATIO, INDEX, RING ; BITMASK : MASK, SCAN, NOISE) |
| K4 | **PITCH** | ±24 demi-tons | patch |
| SELECT | **FINE** | ±50 centièmes | patch |
| SELECT | **SCOOP** | la note part jusqu'à une octave plus bas et remonte en ~25 ms | E |

**Balayage** : un preset peut faire aller et venir un des potards A B C (`mv`, `mv_to`), un aller-retour en 13,7 s. Toucher ce potard l'arrête.

### MOD (SEL, 2e appui) : mouvement de la hauteur (ou du filtre avec OPEN, ou du masque avec MORPH)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **TYPE** | OFF, DROP (chute, « laser »), RISE (montée), SIREN (oscillation), RAND (hasard en rythme), OPEN (le filtre s'ouvre, ~3,5 octaves à fond), MORPH (BITMASK seulement : le masque va et vient) | patch |
| K2 | **AMOUNT** | écart de hauteur, 0 .. 48 demi-tons | E |
| K3 | **SPEED** | durée de la chute ou de la montée, vitesse de la sirène ou du hasard | E |
| K4 | **SHAPE** | courbe : douce, droite, brusque | patch |
| SELECT | **DELAY** | attente avant le mouvement : 0 à ~3,8 s ; à fond = **REL**, au lâcher de la touche | patch |

### MIX (EDIT, 1er appui)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **OSC** | niveau de l'algo | patch |
| K2 | **NOISE** | niveau du bruit blanc | patch |
| K3 | **RING** | part du signal multiplié par une sinusoïde à 1,5 x la note | patch |
| K4 | **ROUGH** | rugosité à ~70 Hz : tremblement et vibrato | E |

### FILT (EDIT, 2e appui)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **CUTOFF** | fréquence du filtre (suit la note à 50 %) | E |
| K2 | **RESO** | résonance | E |
| K3 | **ENV** | combien l'enveloppe fait bouger le filtre à chaque note | E |
| K4 | **DECAY** | vitesse de refermeture (~1,5 ms .. ~0,75 s) | E |
| SELECT | **TYPE** | **LP** passe-bas 24 dB (acid), **BP** passe-bande (cri), **HP** passe-haut, **OFF** : ni filtre ni variante, l'algo nu | patch |
| SELECT | **ACCNT** | part de ENV qui dépend de la vélocité (les accents) | patch |
| SELECT | **ALGO** | la variante d'ACID, en LP seulement (§ 2, D) | patch |

En **BP**, le filtre **monte jusqu'à** CUTOFF en ~6 ms puis redescend de ENV. En **LP**, il part de CUTOFF et s'ouvre au-dessus. La variante COMB a
besoin de la ligne à retard de la voix : avec FBAM, ADDITIF, CROISEE, BANDES, KARPLUS et MESH, qui s'en servent déjà, elle se comporte comme ACID.

### Les autres pages : réglages de Felucca
| Page | Réglages |
|---|---|
| ENV | P_ATK .. P_REL |
| LFO | RATE P_LRATE ; DEPTH vers PITCH (P_LD_PIT), FILT (P_LD_FLT) ou PAN (matrice) ; WAVE P_LWAVE |
| FX | DRIVE (patch, dans la voix), CRUSH (insert), DELAY P_DLY, REVERB P_REV |
| SLICE | P_SLCR, P_SLPAT, P_SLRATE, P_SLDEPTH : réglage de la piste, pas du preset |
| ARP | P_AMODE, P_ARATE, P_AOCT, P_AGATE : réglage de la piste |
| PRST | P_LEVEL, P_VOICE, P_SPRD, TAG (patch) |

## 4. Ce qui ne doit pas changer

Les **193 presets classiques** doivent sonner **au bit près** comme à leur validation, CRI et ACID HI en premier. Contrôle : `proto/sfx_run.sh`
refait leurs WAV, à comparer aux empreintes de `proto/sfx_empreintes.sha`. Vérifié le 2026-12-23 après le découpage en un fichier par algo : les 193 sont
identiques, et les 23 nouveaux algos aussi.

## 5. Choix techniques

- **Latence** : aucune en plus de celle de Felucca (~2,9 ms).
- **Repliement** : ondes classiques limitées en bande (polyBLEP). La saturation, le bruit, la FM et la plupart des nouveaux algos replient dans
  l'aigu : accepté, c'est leur caractère. Pas de suréchantillonnage, trop cher ici.
- **Niveaux (Q15)** : une onde à ±32 767 ; entrée du filtre / 8 en LP, / 2 en BP et HP ; états bornés à ±150 000 ; crête d'une voix ≤ `VOICE_FS`
  (24 000).
- **Lissage** : les potards A B C sont lissés sur ~12 ms ; le reste est recalculé une fois par bloc (0,7 ms).
- **Règles temps réel** : entiers 32 bits, pas de produit 64 bits, pas d'allocation, coût borné. Le chemin est choisi une fois par bloc ; un étage
  réglé à 0 est sauté.
- **Sauvegarde** : rien pour l'instant. Accord de principe (2026-12-21) pour ranger le patch comme FMini, dans la place du patch FM6. Le détail
  sera montré et validé avant d'écrire ce code (règles FLASH de `CLAUDE.md`).

## 6. Coût et mémoire

**CPU** (instructions par échantillon et par voix, comptées sur le Mac, `proto/maquette/faire.sh cout`) :
- la chaîne avec une onde classique : 90 à 156, et jusqu'à 235 avec BITMASK en fondu ;
- un algo s'ajoute à la chaîne, à la place de la scie : son coût est dans [`algos.md`](algos.md) ;
- pour comparer, le moteur le plus cher de Felucca : 309 (`ENG_VCOST`).

**Risques à mesurer en premier sur la cible** : MESH (une seule voix), CROISEE, ADDITIF, SUBHARM ; et les **divisions** de `blep()` (`dsp.c`), que le
Mac sous-estime : BITMASK dans l'aigu, SUBHARM et LORENZ. Piste si c'est trop cher : un inverse calculé une fois par bloc.

| Mémoire | Taille | Limite |
|---|---|---|
| `sfx_part_t`, par piste (POOL) | 9 624 octets | 12 888 (`ENG_MEM_PART`) |
| dont une ligne par voix (COMB, ou l'état de l'algo) | 1 120 octets | — |
| grille de LENIA, une seule | 2 352 octets | — |
| compositions (statique) | ~1,4 Kio | RAM : 72 Kio |
| code des algos | ~12 Kio (estimé pour un autre processeur 32 bits) | flash : ~568 Kio, **place libre non mesurée** |

**À prévoir pour les algos à moins de 8 voix** : une limite de voix par algo, comme `engine_t.poly` dans Felucca. Pas encore codée.
