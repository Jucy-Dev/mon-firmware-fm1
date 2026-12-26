# Comment ça marche

On choisit un **algo**, qui fabrique le son. Puis des pages de réglages le transforment, toujours dans le même ordre. Quatre potards par page, et
c'est tout.

## En une minute

1. Tourne **ALGORITHM** sur l'accueil : le son change, l'écran l'explique.
2. Tourne **PRESETS** : d'autres versions du même algo.
3. Joue au clavier, ou appuie sur **PLAY/STOP** pour lancer la boucle.
4. Appuie sur **SEL** et tourne les **KNOB 1 à 3** : ce sont les réglages propres à l'algo.
5. Appuie sur **EDIT** deux fois et tourne **CUTOFF** : le son s'ouvre et se ferme.

**HOME** ramène à l'accueil. Sur une page, les **KNOB 1 à 4** correspondent aux quatre réglages affichés. **SELECT** passe à un autre réglage,
**ALGORITHM** change sa valeur.

## Le trajet du son

<img src="img/sfx/01-chaine-voix.svg" width="720" alt="ALGO, MIX, FILTRE, DRIVE, RING, ROUGH, AMPLI, de gauche à droite">

Chaque note jouée suit ce chemin, puis passe par les effets. L'ordre compte : le filtre est **avant** la saturation, et c'est ce qui rend l'acid
baveux et les cris stridents.

---

## ALGO : la matière

**SEL**

<img src="interface/img/05-algo.png" width="240" alt="Page ALGO">

| Réglage | Ce qu'on entend |
|---|---|
| **KNOB 1 à 3** | les réglages de l'algo ; leur nom change avec lui ([la liste](algos.md)) |
| **PITCH** | plus grave ou plus aigu, jusqu'à 2 octaves |
| **FINE** | désaccorde très légèrement |
| **SCOOP** | la note part d'en bas et glisse à sa place : un petit « wou » à l'attaque |

## MOD : la note qui bouge

**SEL**, 2e appui

<img src="interface/img/06-mod.png" width="240" alt="Page MOD">

| Réglage | Ce qu'on entend |
|---|---|
| **TYPE** | DROP tombe (laser), RISE monte, SIREN oscille, RAND saute au hasard, OPEN ouvre le filtre, MORPH fait onduler BITMASK |
| **AMOUNT** | un frémissement, ou un saut de 4 octaves |
| **SPEED** | la vitesse du mouvement |
| **SHAPE** | un mouvement doux, droit ou brusque |
| **DELAY** | attend avant de bouger ; à fond (**REL**), bouge quand on lâche la touche |

## MIX : les couches

**EDIT**

<img src="interface/img/07-mix.png" width="240" alt="Page MIX">

| Réglage | Ce qu'on entend |
|---|---|
| **OSC** | le volume de l'algo |
| **NOISE** | ajoute du souffle |
| **RING** | rend le son métallique, comme une cloche fêlée |
| **ROUGH** | ajoute un tremblement rapide : une gorge qui force |

## FILT : l'ouverture

**EDIT**, 2e appui. C'est la page la plus jouée en live.

<img src="interface/img/08-filt.png" width="240" alt="Page FILT">

| Réglage | Ce qu'on entend |
|---|---|
| **CUTOFF** | fermé = sourd, ouvert = brillant |
| **RESO** | fait siffler le filtre ; à fond, il crie |
| **ENV** | combien le filtre bouge à chaque note : le « ouin » |
| **DECAY** | court = claquant, long = le son se referme lentement |
| **TYPE** | LP garde les graves (acid), BP garde une bande étroite (cris), HP garde les aigus (souffles), OFF laisse l'algo nu |
| **ACCNT** | les notes frappées fort s'ouvrent davantage |
| **ALGO** | neuf caractères de filtre en LP : ACID, WOW, GROWL, VOWEL, CRUSH, SING, PING, WAH, COMB |

## ENV : la durée

**ENV**

<img src="interface/img/09-env.png" width="240" alt="Page ENV">

| Réglage | Ce qu'on entend |
|---|---|
| **ATTACK** | court = percussif, long = le son arrive en fondu |
| **DECAY** | le temps pour redescendre après l'attaque |
| **SUSTAIN** | le volume tant que la touche est tenue ; à zéro, la note s'éteint seule |
| **RELEASE** | la traîne après avoir lâché |

## LFO : le mouvement lent

**LFO**

<img src="interface/img/10-lfo.png" width="240" alt="Page LFO">

| Réglage | Ce qu'on entend |
|---|---|
| **RATE** | d'un balancement très lent à un tremblement |
| **DEPTH** | la force du mouvement |
| **DEST** | PITCH = vibrato, FILT = wah-wah, PAN = le son passe de gauche à droite |
| **WAVE** | rond (SIN, TRI), en rampe (SAW), haché (SQR) ou au hasard (S&H) |

## FX : l'espace et la saleté

**FX**

<img src="interface/img/11-fx.png" width="240" alt="Page FX">

| Réglage | Ce qu'on entend |
|---|---|
| **DRIVE** | sature : chaud, puis écrasé |
| **CRUSH** | abîme le son, comme une vieille console |
| **DELAY** | l'écho |
| **REVERB** | la salle, de proche à immense |

## SLICE : le découpage

**FX**, 2e appui

<img src="interface/img/12-slice.png" width="240" alt="Page SLICE">

| Réglage | Ce qu'on entend |
|---|---|
| **MODE** | GATE coupe le son en rythme, STUT le fait bégayer |
| **PAT** | le motif, parmi 16 |
| **RATE** | la vitesse du découpage |
| **DEPTH** | léger = le volume ondule, à fond = de vrais silences |

## PRST : le preset

**GLO**

<img src="interface/img/13-prst.png" width="240" alt="Page PRST">

| Réglage | Ce qu'on entend |
|---|---|
| **VOLUME** | le niveau du preset |
| **MODE** | MONO = une note à la fois, POLY = des accords |
| **SPREAD** | étale les notes entre la gauche et la droite |
| **TAG** | la famille du preset ; sans effet sur le son |

---

## Faire jouer la machine

### ARP : l'arpégiateur

**ARP**. Tiens un accord : les notes défilent l'une après l'autre, au tempo.

<img src="interface/img/14-arp.png" width="240" alt="Page ARP">

| Réglage | Ce qu'on entend |
|---|---|
| **MODE** | l'ordre des notes : montant, descendant, au hasard... |
| **RATE** | la vitesse |
| **OCT** | répète l'accord sur 1 à 4 octaves |
| **GATE** | notes piquées ou liées |

### COMPO : la composition

**ARP**, 2e appui. Un algo choisit les notes et joue avec le timbre en cours.

<img src="interface/img/15-compo.png" width="240" alt="Page COMPO">

| Réglage | Ce qu'on entend |
|---|---|
| **COMPO** | choisit la composition, ou OFF ; le timbre ne change pas |
| **KNOB 2 à 4** | les réglages de la composition ([la liste](algos.md#les-compositions)) |

### STEP et SEQ : la boucle

**SEQ** ouvre STEP, un 2e appui ouvre SEQ. **REC** enregistre ce que tu joues, **PLAY/STOP** lance la boucle.

<img src="interface/img/16-step.png" width="240" alt="Page STEP"> <img src="interface/img/18-seq.png" width="240" alt="Page SEQ">

| Réglage | Ce qu'on entend |
|---|---|
| **STEP**, **NOTE**, **LONG** | le pas à régler, sa note, sa durée |
| **FLAG** | ACC joue la note plus fort, SLD la fait glisser vers la suivante |
| **BPM** | le tempo, de 40 à 240 |
| **LEN** | la longueur de la boucle : 8, 16, 32 ou 64 pas |
| **SWING** | retarde un pas sur deux : le groove balance |
| **GATE** | notes piquées ou liées |
| **CLOCK** (SELECT) | qui donne le tempo : INT le FM-1, USB l'ordinateur, TRS une machine en MIDI |

Pour repartir de zéro, garde **REC** enfoncé 2 secondes : les notes de la boucle s'effacent.

## Ce que le FM-1 retient

Le FM-1 retrouve à l'allumage l'algo, le preset, la composition, la boucle, le tempo et le choix de l'horloge. Pour qu'il les retienne, arrête la boucle et attends une minute
avant d'éteindre.

Les réglages que tu changes dans un son ne s'enregistrent pas : à l'allumage, le preset revient comme il était.

---

## Quelques recettes

| Envie | Réglages |
|---|---|
| Un cri strident | FILT : TYPE BP, RESO haut, ENV haut ; FX : DRIVE haut |
| Un laser | MOD : TYPE DROP, AMOUNT haut, SPEED rapide |
| Une nappe qui respire | algo LORENZ ou LENIA ; ENV : ATTACK et RELEASE longs ; FX : REVERB haut |
| Des bips qui volent d'une oreille à l'autre | algo NUEE, avec un timbre bref comme LOGIC |
| Une note qui bégaie | SLICE : MODE STUT, RATE rapide |

Tous les boutons et les gestes : [L'interface](interface/README.md). Le détail de la chaîne : [Le moteur](moteur.md).
