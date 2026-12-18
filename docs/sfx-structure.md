# Structure du moteur TOXIC (ex-SFX)

> Le moteur s'appelle **TOXIC** depuis le 2026-12-18 (nom affiché). Le fichier `eng_sfx.c`, le prototype
> `proto/sfx_*` et les noms internes `sfx_` gardent l'ancien nom.

> **État : validée, et codée le 2026-12-18** dans `firmware/src/eng_sfx.c` (la spécification est reprise
> en tête du fichier). Prototype : `proto/sfx_run.sh`. Pas encore branché dans le firmware.
> CRI, ACID HI et tous les anciens presets sonnent à l'octet près comme avant, sauf BELL et METAL (FM sans
> feedback, voulu). Ordre des réglages EDIT retenu : E0..E3 = CUT RESO ENV DECAY (les potards HOME de
> Felucca), E4..E7 = SCOOP ROUGH AMNT SPEED. `docs/interface/README.md` reste à mettre à jour.

Objectif : remplacer les 13 « modes » de SFX par **un synthé à structure fixe**, qui correspond
aux 8 pages de l'interface (OSC, MOD, MIX, FILT, ENV, LFO, FX, PRST). Chaque page a 4 potards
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
  réglage ROUTE (un octet du patch), avec quelques ordres prédéfinis, par exemple « DRIVE avant le
  filtre » (son plus rond) ou « RING avant le filtre » (le filtre adoucit le métal). Le coût CPU est
  quasi nul : l'ordre se choisit une fois par bloc, pas à chaque échantillon. L'ordre actuel serait
  l'ordre par défaut.

## 3. Les réglages, page par page

Plage des potards : 0..127, sauf mention contraire. « E » = un des 8 réglages EDIT ; « patch » =
un octet du patch ; « Felucca » = un réglage existant de la piste.

### OSC (SCL, 1er appui)
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **WAVE** | SAW, SQR, FM, NOISE | patch |
| K2 | **PITCH** | ±24 demi-tons (64 = 0) | patch |
| K3 | **FINE** | ±50 centièmes (64 = 0) | patch |
| K4 | **SCOOP** | la note part jusqu'à une octave plus bas et remonte en ~25 ms (celui de SCRCH) | E |
| ALGO | **RATIO** | FM seulement : rapport du modulateur (0.5 … 13, les 16 valeurs de METAL) | patch |
| ALGO | **INDEX** | FM seulement : brillance de la FM | patch |

Avec WAVE = FM (l'ancien METAL), **l'enveloppe du filtre (ENV, DECAY) fait aussi descendre
l'indice FM**. C'est la même idée qu'un filtre qui se referme : un son brillant au départ, qui
s'éteint. Le feedback FM (FDBK) est retiré. Le preset METAL (FDBK 20) changera donc un peu.

### MOD (SCL, 2e appui) : mouvement de la hauteur
| | Réglage | Sens | Rangé dans |
|---|---|---|---|
| K1 | **TYPE** | OFF, DROP (chute, « laser »), RISE (montée), SIREN (oscillation), RAND (hasard en rythme, « blips ») | patch |
| K2 | **AMOUNT** | écart de hauteur, 0 .. 48 demi-tons | E |
| K3 | **SPEED** | durée de la chute ou de la montée, vitesse de la sirène ou du hasard | E |
| K4 | **SHAPE** | courbe : douce (exponentielle) → droite → brusque | patch |

Ce sont des modes de l'ancienne liste de `CLAUDE.md` (LASER, SIREN, BLIPS, RISER), qui deviennent
un simple mouvement de hauteur.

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

### PRST (bouton GLO)
VOLUME = P_LEVEL ; MODE = P_VOICE (MONO / POLY) ; SPREAD = P_SPRD ; TAG = octet du patch.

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

Ce sont des façons de calculer le son, ajoutées au calcul d'ACID. Chacune avait un preset du même
nom, avec les réglages d'ACID HI. Écoute du 2026-12-18 (`build/proto/sfx/sfx_13_WOW.wav` à
`sfx_22_COMB.wav`) :
- **gardées** : WOW, GROWL, VOWEL, RING, CRUSH, SING, PING, WAH, COMB ;
- **retirée** : RATCH (le filtre redéclenché 3 fois par note).

Où elles vont :
- **RING** devient le potard RING du MIX ;
- les 8 autres sont les valeurs du réglage **ALGO** de la page FILT (nom choisi le 2026-12-18), plus
  ACID (aucune variante). Ne pas confondre avec le **potard** ALGO, qui change le réglage souligné.

Les variantes ont été mises au point sur le filtre LP (acid). Avec BP ou HP, celles qui modifient
le filtre lui-même (GROWL, SING) seront adaptées ou sans effet : à voir au moment de les coder.

**Idée retenue pour l'interface** : afficher l'algo du preset, en petit, à côté de son nom. Où et
comment : à décider avec les écrans, car c'est un changement de la charte.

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
  FMini (dans la place du patch FM6 des projets et des presets) **seulement après ton accord**
  (règles FLASH de `CLAUDE.md`).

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

### Mémoire

| Quoi | Où | Taille | Marge |
|---|---|---|---|
| État des variantes (`sfx_part_t` : WOW, filtre doux, lignes COMB) | `eng_mem`, POOL | 8 260 o mesurés | sur 12 888 par piste |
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
