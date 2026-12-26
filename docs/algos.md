# Les 34 algos

Le potard **ALGORITHM** les fait défiler sur l'accueil. Chacun fabrique un son à sa façon. Ils sont
rangés ici dans l'ordre du potard, du plus musical au plus bruitage ; le numéro est celui du pop-up d'algo.

- **Écouter en ligne** : [page d'écoute](https://jucy-dev.github.io/mon-firmware-fm1/), un lecteur par algo. Ici, chaque lien 🔊 télécharge un extrait MP3.
- **A, B, C** : les trois premiers potards de la page ALGO. Ils changent de rôle avec l'algo.
- Tous les algos passent ensuite par la même chaîne de filtre, saturation et effets : [Le moteur](moteur.md).

# Les algos

## Leads

Pour jouer une mélodie, un riff ou une basse.

### 01 ACID

*Une scie ou un carré dans un filtre qui couine.*

Une onde très riche, scie ou carré, passe dans un filtre qui coupe les aigus. Ce filtre a une forte résonance : il siffle à l'endroit où il coupe. À chaque note il s'ouvre d'un coup puis se referme, et c'est ce mouvement qui fait « ouin ». Une saturation écrase ensuite le sifflement, ce qui donne le côté baveux de l'acid. Avec un filtre qui ne garde qu'une bande étroite, le même principe fait les cris.

| Potard | Effet |
|---|---|
| **CUTOFF** | ouvre le filtre : sourd à gauche, clair à droite |
| **RESO** | fait siffler le filtre |
| **DRIVE** | sature, du chaud au baveux |

🔊 [Extrait : ACID HI](sons/01-acid.mp3?raw=true) · Tadao Kikumoto (Roland), pour la TB-303, 1981 · Sources : [Roland TB-303](https://en.wikipedia.org/wiki/Roland_TB-303) ; V. Välimäki, A. Huovilainen, « Antialiasing Oscillators in Subtractive Synthesis », IEEE Signal Processing Magazine, 2007

### 02 SYNC

*Une onde forcée de redémarrer par une autre.*

Une première onde donne la note. Une deuxième, plus rapide, est obligée de repartir de zéro à chaque tour de la première. Quand on accélère la deuxième, la note ne bouge pas mais le timbre se déchire. C'est le lead qui hurle des synthés analogiques.

| Potard | Effet |
|---|---|
| **TENSION** | déchire le son sans changer la note |
| **ROND** | adoucit |
| **ECART** | ajoute une deuxième onde, plus épaisse |

🔊 [Extrait : DECHIRE](sons/02-sync.mp3?raw=true) · inventeur non trouvé ; calcul : Jari Kleimola, Victor Lazzarini, Joseph Timoney, Vesa Välimäki, années 1970 ; calcul de 2010 · Sources : [J. Kleimola et al., « Phaseshaping Oscillator Algorithms for Musical Sound Synthesis », SMC, 2010 (PDF)](https://mural.maynoothuniversity.ie/4100/1/SMC2010.pdf) ; [Oscillator sync](https://en.wikipedia.org/wiki/Oscillator_sync)

### 03 VPS

*Un cosinus dont on tord la lecture.*

Au lieu de filtrer un son, on tord la façon de lire une onde pure : on parcourt le début trop vite, la fin trop lentement. C'était l'idée des Casio CZ. VPS laisse placer librement le point où la lecture change de vitesse, en largeur (PLI) et en hauteur. En montant HAUTEUR, on entend un balayage résonant, alors qu'il n'y a aucun filtre.

| Potard | Effet |
|---|---|
| **PLI** | l'endroit du pli : change la couleur |
| **HAUTEUR** | un balayage résonant |
| **NET** | adoucit les coupures |

🔊 [Extrait : TORDU](sons/03-vps.mp3?raw=true) · Jari Kleimola, Victor Lazzarini, Joseph Timoney, Vesa Välimäki, 2011, d'après Casio en 1984 · Sources : [J. Kleimola et al., « Vector Phaseshaping Synthesis », DAFx-11 (PDF)](https://mural.maynoothuniversity.ie/4096/1/vps_dafx11.pdf) ; [Phase distortion synthesis](https://en.wikipedia.org/wiki/Phase_distortion_synthesis)

### 04 DSF

*Une infinité d'harmoniques en une seule formule.*

Additionner des dizaines d'harmoniques une par une coûte très cher. Moorer a remarqué que cette longue addition a un raccourci : une seule formule donne le total, même pour une infinité d'harmoniques. BRILLANT dit à quelle vitesse elles faiblissent, RAPPORT à quelle distance elles sont. Avec un écart qui n'est pas un nombre entier, le son devient une cloche dure.

| Potard | Effet |
|---|---|
| **RAPPORT** | l'écart entre les harmoniques : entier = musical, sinon cloche |
| **BRILLE** | la quantité d'aigus |
| **BATT.** | un battement lent |

🔊 [Extrait : RAYON](sons/04-dsf.mp3?raw=true) · James A. Moorer (Stanford), 1976 · Sources : [J. A. Moorer, « The Synthesis of Complex Audio Spectra by Means of Discrete Summation Formulae », 1976](https://ccrma.stanford.edu/papers/view/2790) ; [G. Scavone, McGill, Discrete Summation Formulae](https://caml.music.mcgill.ca/~gary/307/week8/node11.html)

### 05 MODFM

*Une FM lisse : les harmoniques montent ensemble.*

La FM classique a un défaut : quand on augmente l'intensité, des harmoniques apparaissent puis disparaissent, et le timbre fait des vagues. En remplaçant une partie du calcul par une exponentielle, les harmoniques montent toutes ensemble, sans trou. INDICE s'ouvre alors comme un filtre, régulièrement. C'est une FM douce et prévisible.

| Potard | Effet |
|---|---|
| **RAPPORT** | l'écart entre les deux ondes |
| **INDICE** | ouvre le son, comme un filtre |
| **DESACC.** | désaccorde : cloche |

🔊 [Extrait : OUVERTE](sons/05-modfm.mp3?raw=true) · Victor Lazzarini et Joseph Timoney, 2010 · Sources : [V. Lazzarini, J. Timoney, « Theory and Practice of Modified Frequency Modulation Synthesis », JAES 58, 2010 (PDF)](https://mural.maynoothuniversity.ie/4697/1/JAES_V58_6_PG459hirez.pdf)

### 06 FOLD

*Une onde dont les sommets se replient.*

Pousse une onde trop fort dans un ampli : ses sommets s'écrasent. Ici, ils se replient vers le bas, comme une feuille qu'on plie. Plus on pousse, plus il y a de plis, et chaque pli ajoute des harmoniques. C'est l'inverse d'un filtre : on part d'un son pur et on l'enrichit. Un quart de l'onde de départ reste dessous, pour garder du poids dans les basses.

| Potard | Effet |
|---|---|
| **PLIS** | le nombre de plis : plus d'harmoniques |
| **SYMETRIE** | penche l'onde : son plus épais |
| **DURETE** | plis ronds ou pointus : doux ou agressif |

🔊 [Extrait : PLIEE](sons/06-fold.mp3?raw=true) · Don Buchla (module 259), années 1970 · Sources : [F. Esqueda et al., modèles numériques de replieurs, 2017 (PDF)](https://acris.aalto.fi/ws/portalfiles/portal/16820117/esqueda_et_al_applsci_07_01328_v2_1.pdf) ; [The Buchla Archives, Timbre](https://www.buchlaarchives.com/blog/timbre-digital-nonlinear-waveshaping)

### 07 FBAM

*Une onde dont le volume se module lui-même.*

Le volume d'une onde pure est commandé par sa propre sortie, un instant plus tôt : elle se pousse elle-même. Au début, l'onde se penche et devient chaude, presque une scie. Si on augmente BOUCLE, elle s'emballe, et une saturation l'empêche d'exploser : c'est là que ça déraille. RETARD éloigne la reprise dans le temps et creuse le son.

| Potard | Effet |
|---|---|
| **BOUCLE** | la force du retour : rond, puis déchaîné |
| **RETARD** | creuse le son |
| **HETERO** | ajoute une couche robotique, plus aiguë |

🔊 [Extrait : DERAILLE](sons/07-fbam.mp3?raw=true) · Jari Kleimola, Victor Lazzarini, Vesa Välimäki, Joseph Timoney, 2011 · Sources : [J. Kleimola et al., « Feedback Amplitude Modulation Synthesis », 2011 (PDF)](https://mural.maynoothuniversity.ie/4193/1/VL_feedback.pdf)

### 08 WALSH

*Une somme d'ondes carrées à deux valeurs.*

On sait fabriquer n'importe quel son en additionnant des ondes rondes. Walsh a montré qu'on peut faire pareil avec des ondes carrées, qui ne valent que +1 ou -1. Ici on en mélange une poignée, choisie par NUMERO : le résultat est un escalier de 16 marches. Le son est creux et rêche, entre l'orgue et le jeu vidéo.

| Potard | Effet |
|---|---|
| **NUMERO** | choisit l'onde carrée dominante : balaie comme un filtre par crans |
| **LARGEUR** | mélange plus ou moins d'ondes voisines |
| **DANSE** | fait bouger le mélange tout seul |

🔊 [Extrait : ORGUE 8B](sons/08-walsh.mp3?raw=true) · Joseph L. Walsh (les fonctions) ; Bernard Hutchins (la synthèse), 1923, en musique dès 1973 · Sources : [B. Hutchins, « Experimental Electronic Music Devices Employing Walsh Functions », JAES 21, 1973](https://www.aes.org/e-lib/browse.cfm?elib=1940) ; [J. D. Tillman, Exploring Walsh Functions](https://till.com/articles/walsh/)

### 09 BITMASK

*Un sinus coupé en 16 tranches, chacune modifiée.*

On coupe une onde pure en 16 tranches. Un masque dit quoi faire de chacune : la garder, la retourner, la couper, la répéter ou la doubler. Chaque coupure ajoute des harmoniques, et 32 masques vont du plus doux au plus haché. Le masque peut avancer pendant la note, en fondu : le timbre se transforme sans à-coups. Kodamo ne publie pas son calcul, celui-ci est le nôtre.

| Potard | Effet |
|---|---|
| **MASK** | choisit le masque, du plus doux au plus haché |
| **SCAN** | fait défiler les masques à chaque attaque |
| **SOUFFLE** | ajoute du souffle |

🔊 [Extrait : SCAN](sons/09-bitmask.mp3?raw=true) · Kodamo (synthétiseur MASK1) pour l'idée ; calcul et masques : maison, 2022 · Sources : [Kodamo Mask 1, MusicRadar](https://www.musicradar.com/news/kodamo-mask-1-synth) ; [J. O. Smith, Introduction to Digital Filters](https://ccrma.stanford.edu/~jos/filters/)

### 10 VOSIM

*Des petites bosses, puis du silence : un nez.*

Quand on parle, les cordes vocales donnent des coups et la bouche résonne après chacun. VOSIM imite ça très simplement : à chaque période, quelques petites bosses de plus en plus faibles, puis du silence. La largeur des bosses fait la voyelle, et elle ne bouge pas quand la note change, comme une vraie bouche. Le résultat est nasal, un robot qui a le nez bouché.

| Potard | Effet |
|---|---|
| **FORMANT** | la voyelle, du sombre au nasillard |
| **BOSSES** | le nombre de bosses : son plus précis |
| **CHUTE** | à quelle vitesse les bosses faiblissent |

🔊 [Extrait : ROBOT](sons/10-vosim.mp3?raw=true) · Werner Kaegi et Stan Tempelaars (Utrecht), 1978 · Sources : [W. Kaegi, S. Tempelaars, « VOSIM, A New Sound Synthesis System », JAES 26, 1978](https://aes2.org/publications/elibrary-page/?id=3271) ; [Csound, opcode vosim](https://csound.com/manual/opcodes/vosim/)

## Nappes

Des notes longues, qui bougent toutes seules.

### 11 ADDITIF

*16 sinus empilés, qui dérivent peu à peu.*

16 ondes pures sont empilées. Quand elles sont bien rangées (1, 2, 3 fois la note), on entend une seule note d'orgue. Dans une vraie corde de piano ou une barre de métal, celles du haut sont un peu trop hautes : c'est ce que fait DERIVE. Un peu, c'est une cloche ; beaucoup, c'est un gong. EXTINCT. fait mourir les aigus d'abord, comme dans un objet réel.

| Potard | Effet |
|---|---|
| **DERIVE** | écarte les harmoniques : orgue, cloche, gong |
| **BRILLE** | la quantité d'aigus |
| **EXTINCT.** | la vitesse à laquelle le son meurt |

🔊 [Extrait : GLAS](sons/11-additif.mp3?raw=true) · Jean-Claude Risset et Max Mathews (la synthèse) ; Harvey Fletcher (la dérive des partiels), années 1960, loi de 1964 · Sources : [H. Fletcher, « Normal Vibration Frequencies of a Stiff Piano String », JASA 36, 1964](https://physics.byu.edu/docs/publication/1501) ; [Inharmonicity](https://en.wikipedia.org/wiki/Inharmonicity) ; [J. O. Smith, Spectral Audio Signal Processing](https://ccrma.stanford.edu/~jos/sasp/)

### 12 TERRAIN

*Un point tourne sur un relief : l'altitude sonne.*

Imagine un paysage de collines et un point qui y tourne en rond très vite. Son altitude, à chaque instant, est le son. Un petit cercle reste sur une pente douce : son pur. Un grand cercle traverse plusieurs collines : son riche. DERIVE fait voyager le cercle dans le paysage, et le timbre change tout seul, sans jamais sauter.

| Potard | Effet |
|---|---|
| **RAYON** | la taille du cercle : pur, puis riche |
| **ORBITE** | la forme du trajet |
| **DERIVE** | fait voyager le point : le timbre évolue seul |

🔊 [Extrait : VOYAGE](sons/12-terrain.mp3?raw=true) · Yasuhiro Mitsuhashi ; relief maison, 1982 · Sources : Y. Mitsuhashi, « Audio Signal Synthesis by Functions of Two Variables », JAES 30, 1982 ; C. Roads, The Computer Music Tutorial, MIT Press, 1996

### 13 SUBHARM

*La note divisée par 2, 3, 4 : un accord dessous.*

D'habitude, un son contient des notes au-dessus de la sienne : 2, 3, 4 fois plus haut. Ici c'est l'inverse : on divise la note par 2, 3, 4, 5, 6. Toutes ces notes graves forment naturellement un accord mineur, soudé à la touche jouée. C'est lourd et tendu : Oskar Sala s'en est servi pour les oiseaux d'Hitchcock. MOUVEM. change les diviseurs un par un.

| Potard | Effet |
|---|---|
| **VOIX** | le nombre de notes graves, 1 à 6 |
| **SCIE** | du rond au brillant |
| **MOUVEM.** | fait changer l'accord tout seul |

🔊 [Extrait : DESSOUS](sons/13-subharm.mp3?raw=true) · Friedrich Trautwein, puis Oskar Sala (Trautonium), 1930 · Sources : [Trautonium](https://en.wikipedia.org/wiki/Trautonium) ; [The Trautonium Project, Doepfer](https://doepfer.de/traut/traut_e.htm)

### 14 LORENZ

*Un papillon chaotique pilote toute la nappe.*

Trois équations très simples sur la météo, dont le résultat ne se répète jamais : un point tourne autour d'une aile de papillon, puis passe à l'autre sans prévenir. Ici, il avance lentement et pilote la nappe. Sa position ouvre le filtre, change le mélange entre 5 scies désaccordées et agrandit la salle. La nappe respire et bascule, sans jamais boucler.

| Potard | Effet |
|---|---|
| **VITESSE** | la vitesse du papillon |
| **PROF.** | la force de ses effets |
| **DESACC.** | l'épaisseur : écarte les 5 scies |

🔊 [Extrait : RESPIRE](sons/14-lorenz.mp3?raw=true) · Edward Lorenz (météorologue, MIT), 1963 · Sources : E. Lorenz, « Deterministic Nonperiodic Flow », Journal of the Atmospheric Sciences 20, 1963 ; [Lorenz system](https://en.wikipedia.org/wiki/Lorenz_system)

### 15 LENIA

*Des créatures floues règlent 8 harmoniques.*

Le jeu de la vie, mais sans tout ou rien : chaque case peut être un peu vivante. Elle regarde un anneau de voisines ; s'il y en a juste assez elle grandit, sinon elle s'efface. Des taches molles apparaissent, avancent et se mélangent, comme des microbes. 8 capteurs sont posés sur la grille : quand une créature passe dessous, une harmonique du son monte.

| Potard | Effet |
|---|---|
| **ESPECE** | l'espèce de créature |
| **VITESSE** | la vitesse d'évolution |
| **ETIRE** | étire les harmoniques : plus étrange |

🔊 [Extrait : ABYSSE](sons/15-lenia.mp3?raw=true) · Bert Wang-Chak Chan, 2018 · Sources : [B. W.-C. Chan, « Lenia, Biology of Artificial Life » (PDF)](https://arxiv.org/pdf/1812.05433) ; [Lenia](https://en.wikipedia.org/wiki/Lenia)

### 16 CROISEE

*Une voix invisible sculpte du vent ou du feu.*

Une voix est calculée, mais on ne l'entend jamais. 8 filtres mesurent sa forme, instant par instant : quelles zones sont fortes, quelles zones sont faibles. 8 autres filtres imposent cette forme à une matière brute : du vent, du métal qui grince ou du feu. On a l'impression que la matière parle. MATIERE passe de l'une à l'autre.

| Potard | Effet |
|---|---|
| **VOYELLE** | ou, o, a, é, i |
| **NET** | de flou à très articulé |
| **MATIERE** | vent, métal qui grince, feu |

🔊 [Extrait : HABITE](sons/16-croisee.mp3?raw=true) · Homer Dudley (Bell Labs), le vocodeur ; Miller Puckette pour la voix intérieure (1995), 1928 à 1939 · Sources : [Homer Dudley](https://en.wikipedia.org/wiki/Homer_Dudley) ; [J. O. Smith, « Dudley's Channel Vocoder »](https://ccrma.stanford.edu/~jos/sasp/Dudley_s_Channel_Vocoder.html) ; [M. Puckette, « Formant-Based Audio Synthesis Using Nonlinear Distortion », 1995 (PDF)](https://musicallyembodiedml.github.io/assets/pdf/paf.pdf)

### 17 SPIRALE

*Une montée qui ne finit jamais.*

Une illusion : le son monte sans arrêt et n'arrive jamais. Plusieurs sons montent ensemble, espacés du même intervalle. Celui du haut s'éteint doucement pendant qu'un autre naît en bas, et l'oreille ne remarque pas l'échange. C'est l'escalier sans fin, idéal avant un drop.

| Potard | Effet |
|---|---|
| **VITESSE** | à gauche ça descend, au milieu ça s'arrête, à droite ça monte |
| **BRILLE** | plus clair ou plus sombre |
| **INTERV.** | resserre les voix entre elles |

🔊 [Extrait : MONTEE](sons/17-spirale.mp3?raw=true) · Roger Shepard ; Jean-Claude Risset pour la montée continue, 1964 · Sources : [Shepard tone](https://mathworld.wolfram.com/ShepardTone.html) ; [Shepard/Risset tones, université de Southampton](https://blog.soton.ac.uk/soundwaves/hearing-sounds/2-shepardrisset-tones/)

## Métal

Ce qui se frappe et résonne : cloches, barres, cordes, peaux, cymbales.

### 18 FM

*Une onde en fait vibrer une autre : du métal.*

On prend un son pur et on fait vibrer sa hauteur, mais si vite que l'oreille n'entend plus un vibrato : elle entend un nouveau timbre. RATIO est le rapport entre les deux vitesses : un nombre entier donne un son musical, un nombre à virgule donne une cloche ou une tôle. INDEX règle la force de la vibration, donc la brillance. C'est le principe du DX7 et du FM-1 d'usine.

| Potard | Effet |
|---|---|
| **RATIO** | l'écart entre les deux ondes : entier = musical, à virgule = cloche ou tôle |
| **INDEX** | la brillance |
| **RING** | ajoute une couche métallique |

🔊 [Extrait : METAL](sons/18-fm.mp3?raw=true) · John Chowning (Stanford), 1967, publiée en 1973 · Sources : [Frequency modulation synthesis](https://en.wikipedia.org/wiki/Frequency_modulation_synthesis) ; [J. O. Smith, Spectral Audio Signal Processing](https://ccrma.stanford.edu/~jos/sasp/) ; J. Chowning, « The Synthesis of Complex Audio Spectra by Means of Frequency Modulation », JAES 21, 1973

### 19 BANDES

*Verre, barre ou bol : frappé ou frotté.*

Un objet qu'on frappe vibre de plusieurs façons à la fois : dans un verre ou un bol, chacune a sa propre note. Ici, chaque vibration est une petite onde qui tourne en rond dans une boucle, avec un filtre qui la garde pure. MATIERE choisit les écarts entre ces notes : barre, verre, bol tibétain, ou un objet impossible. ARCHET frotte au lieu de frapper.

| Potard | Effet |
|---|---|
| **MATIERE** | barre, verre, bol, objet impossible |
| **TENUE** | la durée de résonance |
| **ARCHET** | 0 = frappé ; plus haut = frotté |

🔊 [Extrait : BOL](sons/19-bandes.mp3?raw=true) · Georg Essl et Perry Cook, 1999 · Sources : [Banded waveguide synthesis](https://en.wikipedia.org/wiki/Banded_waveguide_synthesis) ; [G. Essl, thèse, Princeton, 2002 (PDF)](https://www.cs.princeton.edu/techreports/2002/659.pdf)

### 20 KARPLUS

*Une corde de bruit qui tourne en rond.*

On remplit une petite mémoire de bruit et on la relit en boucle : la longueur de la boucle donne la note. À chaque tour, on adoucit un peu le contenu. Le bruit devient alors une corde pincée qui s'éteint. CASSE retourne le signal au hasard : la corde devient une caisse claire. MUTATION, notre ajout, fait sauter la lecture ailleurs dans la boucle.

| Potard | Effet |
|---|---|
| **CASSE** | de la corde à la caisse claire |
| **TENUE** | la durée de la corde |
| **MUTATION** | des sauts qui font glitcher |

🔊 [Extrait : GLITCHEE](sons/20-karplus.mp3?raw=true) · Kevin Karplus et Alex Strong, 1983 · Sources : [Karplus-Strong string synthesis](https://en.wikipedia.org/wiki/Karplus%E2%80%93Strong_string_synthesis) ; [J. O. Smith, « The Karplus-Strong Algorithm »](https://ccrma.stanford.edu/~jos/pasp/Karplus_Strong_Algorithms.html)

### 21 RESSORT

*Un ressort qu'on frappe : piou.*

Dans un ressort, les aigus voyagent plus vite que les graves. Un simple clic en ressort étalé : l'aigu d'abord, le grave ensuite, et on entend « piou », comme un laser de film. Ici, 24 petits filtres retardent chaque hauteur différemment, et le son refait le tour plusieurs fois.

| Potard | Effet |
|---|---|
| **DISPERS.** | du clic au long « piou » |
| **TENUE** | le nombre de tours dans le ressort |
| **ETIRE** | replie le son en plusieurs pious |

🔊 [Extrait : PIOU](sons/21-ressort.mp3?raw=true) · Vesa Välimäki, Jonathan Abel, Julius O. Smith ; Julian Parker (réverbération à ressort), 2009 · Sources : [J. Parker, « Efficient Dispersion Generation Structures for Spring Reverb Emulation », 2011 (PDF)](https://acris.aalto.fi/ws/portalfiles/portal/13004391/art_10.1155_2011_646134.pdf) ; V. Välimäki, J. Abel, J. O. Smith, « Spectral Delay Filters », JAES 57, 2009

### 22 MESH

*Une vraie petite peau de 64 points.*

Une vraie petite peau de tambour simulée : 64 points reliés à leurs voisins, comme un filet élastique. On en soulève un, on lâche, et l'onde se promène, rebondit sur les bords et revient. Le son n'est pas dessiné, il est le résultat de la physique. TENSION raidit la peau quand on frappe fort : la note s'envole puis redescend. C'est l'algo le plus lourd : une seule note à la fois.

| Potard | Effet |
|---|---|
| **TENUE** | la durée de résonance |
| **TENSION** | la note qui s'envole quand on frappe fort |
| **ENDROIT** | frappe au centre ou au bord |

🔊 [Extrait : GONG 2D](sons/22-mesh.mp3?raw=true) · Scott Van Duyne et Julius O. Smith (Stanford), 1993 · Sources : [S. Van Duyne, J. O. Smith, « Physical Modeling with the 2-D Digital Waveguide Mesh », 1993 (PDF)](https://ccrma.stanford.edu/~jos/pdf/mesh.pdf)

### 23 HEXA

*La tôle de la TR-808 : six ondes désaccordées.*

La cymbale de la TR-808 n'est pas du bruit : ce sont six ondes carrées volontairement désaccordées, dont on ne garde que l'aigu. Ça grésille comme du métal. Ici la note déplace les six ondes ensemble, et FER les multiplie entre elles pour un son plus dur.

| Potard | Effet |
|---|---|
| **ECART** | l'écart entre les six ondes ; à 64, celui de la vraie machine |
| **COULEUR** | brut, puis grave, puis aigu |
| **FER** | plus dur, plus métallique |

🔊 [Extrait : CYMBALE](sons/23-hexa.mp3?raw=true) · Roland, pour la TR-808 ; étude du circuit : Kurt Werner, Jonathan Abel, Julius O. Smith (2014), 1980 · Sources : [K. Werner, J. Abel, J. O. Smith, « The TR-808 Cymbal », ICMC-SMC, 2014 (PDF)](https://speech.di.uoa.gr/ICMC-SMC-2014/images/VOL_2/1453.pdf) ; [G. Reid, « Practical Cymbal Synthesis », Sound On Sound, 2002](https://www.soundonsound.com/techniques/practical-cymbal-synthesis)

### 24 PHISEM

*Des grains qui s'entrechoquent dans une coque.*

Simuler chaque grain d'une maraca serait bien trop long. Cook a compté les chocs une fois pour toutes, et on les tire maintenant au sort : juste après la secousse il y en a beaucoup, puis de moins en moins. Chaque choc est un minuscule bruit qui fait résonner la coque. COQUE règle sa taille, RESO la fait passer du gravier à la goutte de verre.

| Potard | Effet |
|---|---|
| **DENSITE** | le nombre de grains |
| **COQUE** | la taille de la coque : grave ou aigu |
| **RESO** | du gravier à la goutte de verre |

🔊 [Extrait : GOUTTES](sons/24-phisem.mp3?raw=true) · Perry Cook (Princeton), 1997 · Sources : [P. Cook, Shakers et PhISEM, Princeton](https://soundlab.cs.princeton.edu/research/controllers/shakers/) ; [G. Scavone, McGill, PhISEM](https://caml.music.mcgill.ca/~gary/618/week12/node12.html)

## Bruitages et FX

Machines, moteurs, cris stridents, insecte, oiseau, vent.

### 25 LOGIC

*Deux ondes mélangées bit à bit : XOR, AND, OR.*

Dans une machine, un son est une suite de nombres écrits en 0 et en 1. Ici, on prend deux ondes pures et on compare leurs chiffres un par un. XOR garde ce qui est différent, AND ce qui est commun, OR tout ce qui est allumé. Le résultat n'a plus rien de naturel : du métal sale, comme une vieille console. La quatrième opération, la plus violente, est à nous.

| Potard | Effet |
|---|---|
| **RAPPORT** | l'écart entre les deux ondes, de 0,5 à 8 fois la note |
| **OPERAT.** | passe de XOR à AND, OR, puis à une somme repliée |
| **BITS** | combien de chiffres participent : peu = discret, beaucoup = sale |

🔊 [Extrait : 4 OPS](sons/25-logic.mp3?raw=true) · pas d'auteur unique ; assemblage maison, années 1980 · Sources : [V.-M. Heikkilä, musique et opérations bit à bit, 2011](https://arxiv.org/abs/1112.1368) ; [J. O. Smith, Introduction to Digital Filters](https://ccrma.stanford.edu/~jos/filters/)

### 26 POKEY

*Le bruit métallique des consoles Atari.*

Les vieilles consoles n'avaient pas de vrai bruit : elles lisaient une suite de 0 et de 1 qui semble due au hasard, mais qui se répète. Très courte, la suite devient une note métallique. En sautant des chiffres, on tombe sur un autre motif : chaque DIVISEUR est un autre timbre.

| Potard | Effet |
|---|---|
| **SUITE** | le motif de départ, du plus court au vrai bruit |
| **DIVISEUR** | un autre timbre à chaque cran |
| **DEFILE** | le diviseur avance tout seul : le son bégaie |

🔊 [Extrait : PUCE](sons/26-pokey.mp3?raw=true) · Atari (puce POKEY), 1979 · Sources : [POKEY](https://en.wikipedia.org/wiki/POKEY)

### 27 BYTEBEAT

*Une formule de calcul jouée comme un son.*

Un compteur avance : 1, 2, 3, 4... On met ce nombre dans une petite formule, et le résultat est envoyé tel quel au haut-parleur. Rien d'autre. Certaines formules produisent pourtant un rythme, une mélodie et un timbre en même temps, avec des motifs qui se répètent en petit et en grand. La note jouée règle la vitesse du compteur. 8 formules au choix, chacune avec deux réglages.

| Potard | Effet |
|---|---|
| **FORMULE** | choisit une des 8 formules |
| **DECAL1** | change le motif |
| **DECAL2** | change le motif, autrement |

🔊 [Extrait : MORCEAU](sons/27-bytebeat.mp3?raw=true) · Ville-Matias Heikkilä, dit viznut, 2011 · Sources : [V.-M. Heikkilä, « Discovering novel computer music techniques by exploring the space of short computer programs »](https://arxiv.org/abs/1112.1368)

### 28 RUNGLER

*Deux ondes se bousculent via 8 bits de mémoire.*

Deux oscillateurs se surveillent. Le second bat la mesure : à chaque coup, il note si le premier est en haut ou en bas, et garde les 8 dernières réponses. Ces réponses changent la hauteur des deux oscillateurs, qui changent les réponses suivantes. La boucle se nourrit d'elle-même : des motifs de bips qui se répètent presque, puis bifurquent. Une seule touche suffit.

| Potard | Effet |
|---|---|
| **HORLOGE** | la vitesse des bips |
| **CHAOS** | la force des sauts de hauteur |
| **COMP.** | du son rond au son carré |

🔊 [Extrait : BIPS](sons/28-rungler.mp3?raw=true) · Rob Hordijk (Benjolin, Blippoo Box), années 2000, décrit en 2009 · Sources : [Rob Hordijk Rungler, sdiy.info](https://sdiy.info/wiki/Rob_Hordijk_Rungler) ; [Rob Hordijk, Synth Anatomy](https://synthanatomy.com/2022/09/rip-rob-hordijk-dutch-synth-designer-dies-at-64.html) ; R. Hordijk, « The Blippoo Box », Leonardo Music Journal 19, 2009

### 29 PULSAR

*Des grains espacés : du battement au drone.*

Un petit paquet d'ondes, puis du silence, et on recommence. À 4 paquets par seconde, on entend un rythme. Vers 20, l'oreille n'arrive plus à les séparer : ils fusionnent en une note grave et granuleuse. La note jouée règle l'intérieur du paquet, TRAINS leur cadence. TROUS en supprime au hasard, ce qui rend la nappe nerveuse.

| Potard | Effet |
|---|---|
| **TRAINS** | la cadence : rythme, puis note grave |
| **CYCLES** | la longueur de chaque grain |
| **TROUS** | supprime des grains au hasard |

🔊 [Extrait : FUSION](sons/29-pulsar.mp3?raw=true) · Curtis Roads, 2001 · Sources : [C. Roads, « Sound Composition with Pulsars », JAES 49, 2001](https://muse.jhu.edu/article/37574) ; C. Roads, Microsound, MIT Press, 2001

### 30 FEEDFM

*Une FM qui se module avec sa propre sortie.*

C'est une FM dont le premier oscillateur se fait vibrer lui-même. Avec un peu de retour, l'onde ronde devient une scie bien brillante. Avec trop, chaque instant contredit le précédent : le son devient un bruit, mais un bruit qui garde la note. On passe de l'un à l'autre vers 90 sur RETRO. À l'attaque, une poussée rend chaque coup plus sale que la suite.

| Potard | Effet |
|---|---|
| **RETRO** | la force du retour : scie, puis bruit vers 90 |
| **RAPPORT** | l'écart entre les deux ondes |
| **INDICE** | la brillance |

🔊 [Extrait : CHAOS](sons/30-feedfm.mp3?raw=true) · Norio Tomisawa (Yamaha), 1978, brevet en 1981 · Sources : [N. Tomisawa, brevet US 4 249 447](https://patents.google.com/patent/US4249447) ; [V. Lazzarini, J. Timoney, « Higher-Order Frequency Modulation Synthesis » (PDF)](https://arxiv.org/pdf/2305.07909)

### 31 LARSEN

*Un micro trop près de son enceinte.*

On approche un micro de son enceinte : le son tourne en rond, grossit à chaque tour et devient un sifflement. HARMON. choisit la hauteur où il accroche, GAIN la violence. MICRO fait bouger le micro : le sifflement lâche une hauteur et saute sur une autre.

| Potard | Effet |
|---|---|
| **HARMON.** | la hauteur où le sifflement accroche |
| **GAIN** | de l'accroche lente à la saturation dure |
| **MICRO** | fait bouger le micro : le sifflement saute |

🔊 [Extrait : ACCROCHE](sons/31-larsen.mp3?raw=true) · Søren Larsen (l'effet) ; Julius O. Smith (la boucle guitare et ampli) ; choix de l'harmonique : maison, vers 1910 · Sources : [J. O. Smith, « Amplifier Feedback », Physical Audio Signal Processing](https://ccrma.stanford.edu/~jos/pasp05/Amplifier_Feedback.html) ; [Audio feedback](https://en.wikipedia.org/wiki/Audio_feedback)

### 32 GENDYN

*L'onde se redessine au hasard à chaque tour.*

L'onde est un dessin fait de quelques points reliés par des droites. À chaque tour, chaque point bouge un peu au hasard, en hauteur et en largeur, sans sortir de ses limites. Le timbre se redessine donc sans cesse. Avec de petits pas, c'est une note qui respire ; avec de grands, un insecte électrique. Xenakis en a tiré une pièce entière, Gendy3.

| Potard | Effet |
|---|---|
| **PAS** | l'agitation de l'onde |
| **DERIVE** | la liberté de la justesse |
| **POINTS** | le nombre de points du dessin |

🔊 [Extrait : RESPIRE](sons/32-gendyn.mp3?raw=true) · Iannis Xenakis, 1991 · Sources : [Gendy3, IRCAM](https://brahms.ircam.fr/en/work/gendy3) ; [N. Collins, code de Gendy pour SuperCollider](https://sources.debian.org/src/supercollider/1%3A3.13.0%2Brepack-3/server/plugins/GendynUGens.cpp) ; I. Xenakis, Formalized Music, Pendragon, 1992

### 33 SYRINX

*La gorge d'un oiseau : souffler et tendre.*

Un oiseau chante avec deux gestes : il souffle, et il tend un muscle. Selon que la tension vient avant ou après le souffle, la syllabe monte, descend ou fait une bosse. Ici, un vrai petit modèle de sa gorge vibre et se tait selon la pression. Très vite, on n'entend plus un oiseau mais un insecte.

| Potard | Effet |
|---|---|
| **GESTE** | le dessin de la syllabe : elle monte, fait une bosse ou descend |
| **VITESSE** | de la note tenue à 45 syllabes par seconde |
| **RAUQUE** | plus rauque, avec plus de souffle |

🔊 [Extrait : MERLE](sons/33-syrinx.mp3?raw=true) · Gabriel Mindlin et son équipe (Buenos Aires), 2011 (le modèle lu) · Sources : [E. Arneodo, Y. Sanz Perl, G. Mindlin, « Acoustic signatures of sound source-tract coupling », 2011](https://pmc.ncbi.nlm.nih.gov/articles/PMC3909991) ; [E. Arneodo et al., « Prosthetic Avian Vocal Organ », PLoS Comput. Biol., 2012](https://pmc.ncbi.nlm.nih.gov/articles/PMC3386162)

### 34 NOISE

*Du bruit blanc sculpté par le filtre.*

Le bruit blanc est une suite de nombres tirés au hasard, 44 100 fois par seconde : toutes les fréquences à la fois, sans note. Seul le filtre lui donne un caractère, comme une main devant une bouche qui souffle : vent, vapeur, sifflement. L'ordinateur n'ayant pas de vrai hasard, une petite recette de décalages de bits en fabrique une imitation, très rapide.

| Potard | Effet |
|---|---|
| **CUTOFF** | place le souffle, du grave à l'aigu |
| **RESO** | le resserre en sifflement |
| **DRIVE** | sature |

🔊 [Extrait : STEAM](sons/34-noise.mp3?raw=true) · George Marsaglia, pour le générateur de hasard, 2003 · Sources : [G. Marsaglia, « Xorshift RNGs », Journal of Statistical Software, 2003](https://www.jstatsoft.org/article/view/v008i14)

# Les presets

- **307 presets propres**, rangés sous leur algo.
- **8 presets communs** : NU, NAPPE, ACID, CRI, RING, LASER, SIRENE, CRUSH. Ils habillent presque tous les algos et restent en place quand on
  change d'algo : idéal pour comparer.

# Ajouter un algo

1. Un fichier `firmware/src/algos/alg_nom.c`, avec le même en-tête que les autres.
2. Une ligne **à la fin** de `ALGS[]` (`algos.c`).
3. Sa fiche dans `proto/maquette/fiches.py`, ses textes et ses presets **à la fin** de la liste de `proto/maquette/liste.py`, son nom à la bonne place dans `ORDRE`.
4. Son animation d'accueil dans `firmware/src/tox_anim.c`, à la fin de `AN_SCENES[]`.
5. `proto/maquette/faire.sh essais`, puis `proto/maquette/faire.sh site` pour l'extrait audio.
