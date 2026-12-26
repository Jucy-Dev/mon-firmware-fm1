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

**Les écrans** : [Accueil](#laccueil--choisir) · [ALGO](#algo--la-matière) · [MOD](#mod--la-note-qui-bouge) · [MIX](#mix--les-couches) ·
[FILT](#filt--louverture) · [ENV](#env--la-durée) · [LFO](#lfo--le-mouvement-lent) · [FX](#fx--lespace-et-la-saleté) ·
[SLICE](#slice--le-découpage) · [PRST](#prst--le-preset) · [ARP](#arp--larpégiateur) · [STEP et SEQ](#step-et-seq--la-boucle)

Sur toutes les pages de réglages : les onglets en haut, un dessin qui suit les réglages, les quatre potards, puis le preset et l'algo en bas. Le nom
**rose et souligné** est le réglage choisi par SELECT.

## Le trajet du son

<img src="img/sfx/01-chaine-voix.svg" width="720" alt="ALGO, MIX, FILTRE, DRIVE, RING, ROUGH, AMPLI, de gauche à droite">

Chaque note jouée suit ce chemin, puis passe par les effets. L'ordre compte : le filtre est **avant** la saturation, et c'est ce qui rend l'acid
baveux et les cris stridents.

---

## L'accueil : choisir

**HOME**

<img src="interface/img/00-accueil.png" width="240" alt="Accueil de l'algo LOGIC">

**À l'écran** : le nom de l'algo, sa famille et le tempo ; une animation qui bouge avec les notes ; l'explication de l'algo ; le preset en cours entre
accolades.

| Potard | Ce qu'il fait |
|---|---|
| **ALGORITHM** | change d'algo ; un pop-up le présente en une phrase |
| **PRESETS** | change de preset |

## ALGO : la matière

**SEL**

<img src="interface/img/05-algo.png" width="240" alt="Page ALGO">

**À l'écran** : le nom de l'algo, sa famille et une phrase qui le résume. SCOOP est sur la ligne au-dessus des potards.

| Réglage | Ce qu'on entend |
|---|---|
| **KNOB 1 à 3** | les réglages de l'algo ; leur nom change avec lui ([la liste](algos.md)) |
| **PITCH** | plus grave ou plus aigu, jusqu'à 2 octaves |
| **SCOOP** | la note part d'en bas et glisse à sa place : un petit « wou » à l'attaque |

## MOD : la note qui bouge

**SEL**, 2e appui

<img src="interface/img/06-mod.png" width="240" alt="Page MOD">

**À l'écran** : le trajet de la hauteur pendant la note, de gauche à droite. Une ligne plate : rien ne bouge.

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

**À l'écran** : une jauge par couche. Vide : la couche est absente.

| Réglage | Ce qu'on entend |
|---|---|
| **OSC** | le volume de l'algo |
| **NOISE** | ajoute du souffle |
| **RING** | rend le son métallique, comme une cloche fêlée |
| **ROUGH** | ajoute un tremblement rapide : une gorge qui force |

## FILT : l'ouverture

**EDIT**, 2e appui. C'est la page la plus jouée en live.

<img src="interface/img/08-filt.png" width="240" alt="Page FILT">

**À l'écran** : la courbe du filtre, des graves à gauche aux aigus à droite. La partie rayée est ce que le filtre laisse passer ; la bosse, c'est RESO.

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

**À l'écran** : le volume dans le temps. Les trois carrés blancs marquent la fin de l'attaque, celle de la descente et le lâcher de la touche.

| Réglage | Ce qu'on entend |
|---|---|
| **ATTACK** | court = percussif, long = le son arrive en fondu |
| **DECAY** | le temps pour redescendre après l'attaque |
| **SUST.** | le volume tant que la touche est tenue ; à zéro, la note s'éteint seule |
| **REL.** | la traîne après avoir lâché |

## LFO : le mouvement lent

**LFO**

<img src="interface/img/10-lfo.png" width="240" alt="Page LFO">

**À l'écran** : l'onde du mouvement. Plus elle est serrée, plus il est rapide ; plus elle est haute, plus il est fort.

| Réglage | Ce qu'on entend |
|---|---|
| **RATE** | d'un balancement très lent à un tremblement |
| **DEPTH** | la force du mouvement |
| **DEST** | ce qui bouge. PITCH = vibrato, FILT = wah-wah, PAN = le son passe de gauche à droite, VOL. = tremblement. Aussi les 3 potards de l'algo, les enveloppes, MOD, ROUGH et les effets : [toute la liste](interface/README.md#lfo--le-mouvement-lent) |
| **WAVE** | rond (SIN, TRI), en rampe (SAW), haché (SQR) ou au hasard (S&H) |

## FX : l'espace et la saleté

**FX**

<img src="interface/img/11-fx.png" width="240" alt="Page FX">

**À l'écran** : les quatre effets dans l'ordre. Une case se remplit avec son réglage ; éteinte, l'effet est à zéro.

| Réglage | Ce qu'on entend |
|---|---|
| **DRIVE** | sature : chaud, puis écrasé |
| **CRUSH** | abîme le son, comme une vieille console |
| **DELAY** | l'écho |
| **REVERB** | la salle, de proche à immense |

## SLICE : le découpage

**FX**, 2e appui

<img src="interface/img/12-slice.png" width="240" alt="Page SLICE">

**À l'écran** : les 16 pas du motif. Une grande barre laisse passer le son, un petit carré le coupe.

| Réglage | Ce qu'on entend |
|---|---|
| **MODE** | GATE coupe le son en rythme, STUT le fait bégayer |
| **PAT** | le motif, parmi 16 |
| **RATE** | la vitesse du découpage |
| **DEPTH** | léger = le volume ondule, à fond = de vrais silences |

## PRST : le preset

**GLO**

<img src="interface/img/13-prst.png" width="240" alt="Page PRST">

**À l'écran** : le nom du preset, puis la place des voix entre la gauche (L) et la droite (R). Un point blanc est une voix qui sonne.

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

**À l'écran** : l'ordre des notes, de gauche à droite, les plus aiguës en haut. Un trait pointillé sépare deux octaves.

| Réglage | Ce qu'on entend |
|---|---|
| **MODE** | l'ordre des notes : montant, descendant, au hasard... |
| **RATE** | la vitesse |
| **OCT** | répète l'accord sur 1 à 4 octaves |
| **GATE** | notes piquées ou liées |

### STEP et SEQ : la boucle

**SEQ** ouvre STEP, un 2e appui ouvre SEQ. **REC** enregistre ce que tu joues, **PLAY/STOP** lance la boucle.

<img src="interface/img/16-step.png" width="240" alt="Page STEP"> <img src="interface/img/18-seq.png" width="240" alt="Page SEQ">

**À l'écran, STEP** : 16 pas, une barre par note, placée à sa hauteur. Longue, et plus sombre après le premier pas : la note est
tenue ; épaisse : elle est accentuée ; pointillé : elle glisse. La colonne claire est le pas qui joue, le tiret en dessous le pas à régler.

**À l'écran, SEQ** : les 64 pas de la boucle. Vif : une note commence ; plus sombre : elle est tenue ; blanc : le pas qui joue ; case vide : hors de la
boucle.

| Réglage | Ce qu'on entend |
|---|---|
| **STEP**, **NOTE**, **LONG** | le pas à régler (potard 1 ou ALGORITHM), sa note, sa durée |
| **FLAG** | ACC joue la note plus fort, SLD la fait glisser vers la suivante |
| **BPM** | le tempo, de 40 à 240 |
| **LEN** | la longueur de la boucle : 8, 16, 32 ou 64 pas |
| **SWING** | retarde un pas sur deux : le groove balance |
| **GATE** | notes piquées ou liées |
| **CLOCK** (SELECT) | qui donne le tempo : INT le FM-1, USB l'ordinateur, TRS une machine en MIDI |

Pour repartir de zéro, garde **REC** enfoncé 2 secondes : les notes de la boucle s'effacent.

## Ce que le FM-1 retient

Le FM-1 retrouve à l'allumage l'algo, le preset, la boucle, le tempo et le choix de l'horloge. Pour qu'il les retienne, arrête la boucle et attends une minute
avant d'éteindre.

Les réglages que tu changes dans un son ne s'enregistrent pas : à l'allumage, le preset revient comme il était.

---

## Quelques recettes

| Envie | Réglages |
|---|---|
| Un cri strident | FILT : TYPE BP, RESO haut, ENV haut ; FX : DRIVE haut |
| Un laser | MOD : TYPE DROP, AMOUNT haut, SPEED rapide |
| Une nappe qui respire | algo LORENZ ou LENIA ; ENV : ATTACK et REL. longs ; FX : REVERB haut |
| Un son qui vole d'une oreille à l'autre | LFO : DEST PAN, DEPTH haut |
| Une boucle où chaque note est différente | LFO : DEST DECAY ou un potard de l'algo, WAVE S&H |
| Une montée avant le drop | algo SPIRALE, VITESSE à droite |
| Une cymbale de boîte à rythmes | algo HEXA, preset CYMBALE |
| Une note qui bégaie | SLICE : MODE STUT, RATE rapide |

Tous les boutons et les gestes : [L'interface](interface/README.md). Le détail de la chaîne : [Le moteur](moteur.md).
