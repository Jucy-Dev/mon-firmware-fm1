# Journal des sessions

Compte rendu de chaque session de travail, la plus récente en premier.
Règles d'écriture et de lecture : voir « Suivi entre les sessions » dans `CLAUDE.md`.
Une seule entrée porte le titre « Derniers changements » : la plus récente.

## Derniers changements — 2026-12-23

Douzième session : **le projet change de direction**. Au lieu d'un seul moteur à structure fixe, le firmware propose **34 algos** choisis avec le potard
ALGORITHM. Ils ont été choisis à l'écoute, écrits en C, et une **maquette jouable** au visuel du FM-1 permet de tout essayer.

### Fait
- **Écoute de nouveaux algos**, en 4 pages : 25 synthèses, puis 4 algos qui composent, puis 6 (rythmes, mélodies sombres, nappes), puis 5 timbres.
  Tous calculés en direct dans le navigateur par le C entier écrit pour le FM-1.
- **Tri** : choix de l'utilisateur, puis doublons retirés (mesure de ressemblance sur 220 réglages par algo). Restent **27 timbres et 7
  compositions**. Liste, raisons et règles : `docs/algos.md`.
- **Un fichier par algo** dans `firmware/src/algos/` (27 `alg_*.c`, 7 `cmp_*.c`), avec en-tête : idée, calcul, auteur, 3 sources au plus, potards,
  coût. Registres `algos.c` et `compos.c` ; tables par `tools/gen_alg_tables.py`.
- **`firmware/src/eng_sfx.c`** : les algos y sont intégrés comme une onde de plus (`SFX_ALGO`), suivis de la chaîne commune. Filtre OFF ajouté ; patch de
  16 à 24 octets (algo, potards A B C, balayage lent d'un potard).
- **Bug corrigé** : changer d'algo (ou activer COMB) pendant qu'une note sonne faisait lire l'état d'un autre algo.
- **Maquette jouable** (`proto/maquette/faire.sh`) : le FM-1 dessiné, boutons et potards actifs, toutes les pages, séquenceur, ARP, LFO, SLICER et effets
  imités. Police Tiny5 en table de pixels : plus besoin de connexion.
- **Écrans** : accueil refait (nom, type, animation propre à l'algo, texte en 16 px, presets en tout petit), pop-up d'algo, page ALGO à la place
  d'OSC, page COMPO (ARP, 2e appui).
- **Docs** : `docs/algos.md` (nouveau), `docs/moteur.md` (ex `sfx-structure.md`), `docs/interface/README.md` et ses 22 images, charte, notes du manuel,
  `README.md`, `CLAUDE.md`, licences (Tiny5).
- **Retirés** : anciennes captures, `proto/sfx_gen*`, `proto/ecoute.py`. Les anciennes maquettes et les
  pages d'écoute du banc d'essai sont effacées ; les sources des algos écartés (jamais versionnées) restent dans
  `build/proto/banc-essai-retire/sources/`. Effacés aussi : les sons des anciennes écoutes ; les empreintes des 193 presets sont
  gardées dans `proto/sfx_empreintes.sha`. Page d'écoute actuelle : les 34 algos, un son et une fiche chacun (année, auteur, explication,
  sources : `proto/maquette/fiches.py`).

- **Fiches des 34 algos** (`proto/maquette/fiches.py`) : année, auteur, explication sans jargon, 3 sources au plus. Recopiées dans l'en-tête des
  fichiers C, et affichées avec un son par algo dans la page d'écoute. Plusieurs dates et références citées de mémoire ont été corrigées.

### Décisions
- ALGORITHM choisit l'algo **sur l'accueil seulement** ; sur une page, il change le réglage choisi par SELECT.
- Une **composition joue avec le timbre en cours** (celui d'avant le geste) ; ses presets chargent leur propre timbre.
- L'animation de l'algo **n'est que sur l'accueil**.
- Violet secondaire : `#8A2BE2` reste l'officiel (PDF, documents) ; `#A65CF0` est une variante permise **sur l'écran seulement**, pour les petits textes.

### Vérifié
- Les 193 presets TOXIC et les 23 nouveaux timbres sortent **au bit près** comme avant le découpage en fichiers.
- 448 presets et 504 000 blocs de réglages au hasard sous sanitizers : aucun débordement, crête d'une voix sous 24 000.
- Mémoire par piste : 9 624 octets sur 12 888, plus 2 352 pour LENIA.

### Pas fini / pas vérifié
- **Toujours rien de branché ni de compilé pour le FM-1** : ni Docker ni toolchain, donc ni `build.sh` ni `tests/run_tests.sh` lancés. Coûts CPU et
  nombres de voix = estimations faites sur le Mac.
- **À valider dans la maquette** : la liste finale des 34 algos, les gestes, le remplacement du réglage de MARCHE (l'ancien bitmask du banc est
  retiré : « RAMPE » joue BITMASK avec le preset RING), les sons proposés pour CELLULES et NUEE, et le timbre en cours à la place du métal dans EUCLIDE et MORSE.
- **Pas encore codé** : SAVE (rien n'est décidé), la limite de voix des algos chers (MESH : une seule voix).
- PHISEM se secoue à 140 BPM fixe, pas calé sur le tempo.
- Les liens des sources sont vérifiés ; 9 publications d'origine, sans lien, sont citées sans avoir été relues.

### Prochaine étape
1. Valider la maquette, corriger ce qui gêne.
2. Installer Docker Desktop (par l'utilisateur), puis `./setup_mac.sh`.
3. Brancher le moteur (skills de décision), mesurer la flash et le CPU sur la cible : MESH, CROISEE, ADDITIF, SUBHARM et BITMASK d'abord.
4. Coder l'interface d'après la maquette.

## Session du 2026-12-22

Onzième session : **toutes les questions d'interface sont tranchées**. La maquette est mise à jour avec les
nouveaux écrans, et les docs sont remises à jour, avec un schéma de chaîne pour chaque variante d'acid. Aucun
code du firmware n'a changé.

### Fait
- **Point « que reste-t-il avant d'implémenter »** : côté son, plus rien ; avant le branchement, rien à décider.
  Les questions d'interface ouvertes ont été relevées dans les docs (15, plus l'accord pour la sauvegarde).
- **Page de choix avec simulations d'écran** : `build/proto/choix-interface.html` (non versionné), 16
  questions, 2 ou 3 propositions dessinées chacune, une recommandation marquée, choix à copier.
- **Décisions de l'utilisateur** (2026-12-21) :
  - **REC** : pas de pop-up. L'état REC, en haut à droite, est en violet principal et clignote. REC LIVE ou
    REC STEP dépend de la boucle (lancée ou arrêtée) ;
  - **effacer la boucle** : REC + PLAY/STOP maintenus 1 s, pop-up `{ CLEAR ? }` avec une barre ;
  - **ARP dès la v1** : l'arpégiateur de Felucca (MODE, RATE, OCT, GATE ; pas de LATCH dans Felucca) ;
  - **FLAG** : NONE, ACC, SLD, A+S (les deux gardés) ;
  - **onde MASK** : on dessine la forme du masque en cours ;
  - **SLICE** : page du 2e appui sur FX (MODE, PAT, RATE, DEPTH). Réglage de la piste : format des presets
    inchangé ;
  - **accueil** : `#CRI - 26 PRESETS` à la place de « Psychollapse » (famille en violet 16 px, reste en blanc
    8 px), carrousel rangé par famille et renuméroté ; noms de 8 caractères au plus ;
  - **variante d'acid à côté du nom** : non pour la v1 ;
  - **OCT tenu + ALGO** = transposition (geste d'usine gardé) ; **MONO / POLY** changent le mode du preset
    (pop-up, même réglage que MODE de la page PRST) ; **OP1 à OP6** = raccourcis vers OSC, MOD, MIX, FILT, ENV,
    LFO ;
  - **pop-ups** : fond assombri seul en v1 (le flou plus tard) ;
  - **réglages des pages** : validés en l'état, ajustés après l'émulateur ;
  - **sauvegarde du patch** : accord de principe pour le ranger comme FMini, dans la place du patch FM6, sans
    changer le format. Le détail sera montré avant de coder.
- **Maquette** (https://claude.ai/artifact/QwyzjcEMejYhMW2vEQ7QrF, version 1797927922-b052) :
  - accueil avec l'en-tête famille et le carrousel par famille (TEMPLE → SHRIEK change l'en-tête) ;
  - STEP : FLAG NONE, REC violet qui clignote ;
  - le pop-up REC est retiré, remplacé par le pop-up CLEAR ;
  - une nouvelle rangée : OSC avec MASK, SLICE, ARP, pop-ups MONO et TRANSPOSE, plus des notes à jour.
- **Docs remises à jour** :
  - `docs/sfx-structure.md` : un schéma de chaîne **pour chaque variante d'acid** (il manquait) ; schémas A, C,
    E, F et H complétés (ROUGH, bruit, SCOOP, filtres de WIND, anti-DC) ; le nombre de presets générés par
    famille ; un résumé de l'état en tête ; ALGO sans effet en BP / HP ; SLICE et ARP au § 3 ; l'accord de
    principe pour la sauvegarde ;
  - `docs/interface/README.md` : toutes les décisions, les sections 7b SLICE, 11 ARP et le pop-up CLEAR, la
    table « Autres touches et gestes », l'état « décisions prises » ;
  - `docs/charte-graphique.md` : l'en-tête de l'accueil, REC violet qui clignote, pop-ups de commande, pages
    ARP et SLICE, règle des 8 caractères, l'ancien titre marqué comme retiré ;
  - `docs/produits/README.md` : la transposition gardée, le rôle des touches OP et MONO / POLY ;
  - `CLAUDE.md` : 193 presets, SLICE et ARP dans l'objectif, plan à jour (sans le Minimoog de FMini), le SLICER
    décidé ;
  - `README.md` : le moteur s'appelle TOXIC, 193 presets, lien vers le journal.
- **Captures** (`docs/interface/img/`, rendues avec Chrome sans fenêtre depuis la maquette) : 00, 10 et 11
  refaites ; 14 à 19 nouvelles (OSC MASK, SLICE, ARP, CLEAR, MONO, TRANSPOSE).

### Pas fini / pas vérifié
- **Les commits ne sont pas dans le dépôt** : en fin de session, `git status` montre encore tout le travail des
  sessions 10 et 11 comme non commité (le dernier commit est celui de l'onde MASK, `ef91182`).
- L'accueil de la maquette (animé) n'a pas été vérifié dans la maquette elle-même, seulement en capture.
- Les anciennes pages de la maquette (OSC, MIX…) ne sont pas encore aux tailles natives ; `09-popup-preset.png`
  montre encore le fond flouté ; la plupart des captures gardent l'ancienne numérotation des presets.
- Ce qui se passe quand SEQ et ARP sont actifs ensemble : à vérifier dans l'émulateur.
- Toujours rien de branché ni de compilé : ni Docker ni toolchain.

### Prochaine étape
1. Installer Docker Desktop (par l'utilisateur), puis `./setup_mac.sh`.
2. Brancher TOXIC (n°14), mesurer la flash et le CPU sur la cible (MASK et le pire preset en priorité), régler
   `ENG_VCOST`.
3. Coder l'interface (`sfx_app.c`) d'après la maquette, séquenceur et ARP compris.

## Session du 2026-12-21 (presets)

Dixième session : **la banque de presets de TOXIC est complète et validée : 193 presets.** On est parti des
34 presets validés à l'écoute. 166 variations ont été générées avec des contrôles automatiques, puis triées à
l'écoute par l'utilisateur. Le moteur n'est toujours pas branché dans le firmware.

### Fait
- **Point sur ce qui restait avant l'implémentation** : la banque n'avait que 34 presets pour un objectif d'environ
  200 (`CLAUDE.md`). Le registre en accepte au plus 255 (`npresets` est un `uint8_t`).
- **Générateur `proto/sfx_gen.c`** (lancé par `proto/sfx_gen.sh`) : des variations « aléatoires guidées » des presets
  validés, famille par famille (A à H de `docs/sfx-structure.md` § 2). Un parent validé est tiré, puis quelques
  réglages changent, en restant dans les choix de sa famille. Un candidat n'est gardé que s'il passe les contrôles :
  - il sonne, aucune voix au-dessus de `VOICE_FS`, rien de saturé ;
  - son niveau et sa brillance restent dans ceux des presets validés ;
  - son coût CPU ne dépasse pas celui du preset validé le plus cher (212 instructions, compteur de macOS) ;
  - il est assez différent des autres : empreinte (énergie par bande et par moment de la phrase), seuil au 5e
    centile des distances entre presets validés. Le 15e centile, essayé d'abord, ne laissait presque rien passer.
  - La graine est fixe : relancer donne les mêmes presets. Les noms sont des mots anglais, 8 caractères au plus.
- **`proto/sfx_gen_insert.py`** recopie les presets générés dans `eng_sfx.c`, entre des repères. Il refuse
  maintenant d'écraser le bloc, marqué « triés à l'écoute ».
- **`proto/ecoute.py`** lit aussi les MP3, pour les pages de beaucoup de sons : 166 sons tenaient en 12,5 Mo au
  lieu d'environ 90 Mo en WAV.
- **Tri à l'écoute** : 146 presets gardés tels quels, 7 retirés (WAIL, STRIX, CALL, SOUR, RADAR, KLAXON, FUZZ) et
  13 retouchés à la main d'après les remarques (COBALT, TITAN, CYMBAL, RAZOR, CORRODE, FIZZ, GRIND, PLINK, TING,
  BOING, WIND, SPRAY, SHAKER). Les 13 retouches ont été réécoutées, et toutes sont gardées.
- **Vérifications** : les 193 presets sont rendus avec les sanitizers sans erreur. Les 34 presets validés et les
  146 générés non retouchés sont identiques à l'octet près à ce qui a été écouté.
- **Docs** : `docs/sfx-structure.md` décrit la banque complète, sa méthode et son tri.

### Décisions
- **Banque validée : 193 presets.** Ordre : les 34 validés d'abord, puis les générés, rangés par famille.
- Les presets générés font partie de la banque au même titre que les autres (le bloc ne doit plus être régénéré).

### Pas fini / pas vérifié
- La place en flash de la banque est estimée à environ 10 Kio, mais pas mesurée (pas de build).
- Le classement des 193 presets dans l'interface (un carrousel ou des catégories par TAG) reste à décider.
- Le CPU sur la cible, l'onde MASK dans la maquette, les points ouverts du séquenceur, le SLICER dans les presets
  et la sauvegarde en flash : comme à la session précédente.

### Prochaine étape
1. Installer Docker Desktop (par l'utilisateur), puis `./setup_mac.sh`. Brancher TOXIC (n°14), mesurer la flash
   et le CPU sur la cible, MASK et le pire preset en priorité, puis régler `ENG_VCOST`.
2. Décisions d'interface (MASK dans la maquette, séquenceur, classement des presets), puis `sfx_app.c`.

## Session du 2026-12-21 (bitmask)

Neuvième session : **la synthèse bitmask**. TOXIC reçoit une 5e forme d'onde, **MASK**, et un 6e type de
MOD, **MORPH**. Les sons ont été choisis en 4 tours d'écoute, en se rapprochant d'une démo Kodamo fournie par
l'utilisateur. Résultat : **5 presets gardés, 34 presets en tout**. Le coût CPU est mesuré sur le Mac et les
docs sont à jour. Le moteur n'est toujours pas branché dans le firmware.

### Fait
- **Recherche** : le principe public du Kodamo MASK1 EX MK2 est une sinusoïde coupée en tranches, chaque tranche
  inversée, répétée ou coupée. Kodamo ne publie pas son algorithme : le nôtre et ses masques sont à nous, rien
  n'est repris. La vidéo de référence de l'utilisateur est « Understanding the Mask1/EX Slurred mode » (Kodamo).
  Son MP3 a été déposé dans `tmp_docs/`, puis converti et mesuré (spectre, harmoniques) avec de petits
  programmes C dans le dossier temporaire de la session.
- **Moteur `firmware/src/eng_sfx.c`** :
  - **onde MASK** : la période est coupée en 16 tranches (K garder, F inverser, M couper, R répéter la
    précédente, D doubler). Les sauts entre tranches sont adoucis par polyBLEP jusqu'à ~2,7 kHz ;
  - **32 masques en deux banques** : HACHÉE (0-15, plusieurs masques sans fondamentale, pour les bruitages) et
    DOUCE (16-31 : fondamentale toujours là, une tranche changée à chaque pas, brillance régulière). La banque
    douce a été trouvée par une recherche, et ses harmoniques vérifiées par DFT ;
  - **fondu** entre deux masques voisins (position en 1/16 de masque) ; le masque ne change qu'au début d'une
    période, et un balayage reste dans sa banque ;
  - **filtre anti-DC** (moyenne glissante, coupure ~14 Hz, départ à la valeur moyenne du masque,
    `SFX_MASK_DC[]`) : certains masques avaient jusqu'à 1/3 de la pleine échelle de DC, qui faisait un « toc »
    grave à chaque note ;
  - les octets **RATIO / INDEX** du patch servent à MASK : n° du masque (0-31) et **SCAN** (le masque monte avec
    l'enveloppe du filtre). **Le format du patch ne change pas** ; `ratio` est borné à 31 avec MASK, à 15 sinon ;
  - **MOD MORPH** : le masque va et vient (calcul de SIREN), sans bouger la note ; il est ajouté en fin de liste ;
  - presets gardés : **BITS** (flûte), **SCAN** (orgue), **DRIFT** (nappe), **VELVET** (le plus proche de la
    démo : 1 à 3 dB par octave), **SHARDS** (éclats métalliques). Retirés : BIT ACID, BIT CRI, GLITCH, BITS HAUT.
- **Prototype** :
  - `proto/sfx_wav.c` : phrase NAPPE (mélodie liée puis accord tenu) pour MASK avec MORPH ou banque douce, et
    arpège pour MASK lent ;
  - `proto/ecoute.py` : la page contient le 4e tour (`id` toxic-mask-2026-12-21d ; tours précédents
    toxic-mask-2026-12-21 à -21c).
  - Références dans `build/proto/ref/` (non versionné) : `avant-mask/`, `mask-tour1/` à `mask-tour3/`, et
    `kodamo_extrait.wav` (9 s de la démo).
- **Coût CPU** (Mac, instructions par échantillon et par voix, 8 notes) : MASK fait 146 à 235, contre 156 au plus
  pour les autres presets de TOXIC et 309 pour le moteur le plus cher de Felucca. Le pire cas est DRIFT dans
  l'aigu. **Risque sur la cible** : les divisions de `blep()` (jusqu'à 64 par période pendant un fondu, ~1,5
  par échantillon et par voix au do 6) ; la mesure du Mac les sous-estime.
- **Mémoire** : `sfx_part_t` passe à 8 828 o (+32), il reste ~4 Kio par piste ; les masques prennent 608 o en flash.
- **Docs** :
  - `docs/sfx-structure.md` : état en tête, famille **H. Bitmask** au § 2 (principe, banques, fondu, anti-DC,
    référence, tableau des presets), réglages OSC et MOD au § 3, mesure CPU et mémoire au § 7 ;
  - `docs/interface/README.md` : sur la page OSC, les deux réglages ALGO selon l'onde (RATIO / INDEX en FM,
    MASK / SCAN en MASK) ; sur la page MOD, MORPH.
- **Vérifications à chaque tour** : les 29 presets d'avant sont **identiques à l'octet près**, aucune voix ne
  dépasse `VOICE_FS`, et les sanitizers sont restés muets. Les 5 presets MASK finaux sont identiques aux
  versions écoutées et validées.

### Décisions
- La bitmask reste **une onde de TOXIC**, pas un moteur à part (décision de la session précédente, confirmée
  par l'utilisateur, qui a validé les sons sous cette forme).
- Le son visé : **doux, flûte / orgue, qui évolue** pendant la note (réponses de l'utilisateur, puis la démo).
- Le **mode Slurred** du MASK1 (deux notes liées qui glissent, même en polyphonie) est un mode de jeu (gestion des
  voix, `voice.c`), pas un son : **non fait**.

### Pas fini / pas vérifié
- Le **coût CPU sur le FM-1** n'est pas mesuré (8 voix de DRIFT dans l'aigu), ni `ENG_VCOST`. Piste si c'est trop
  cher : une multiplication par un inverse calculé par bloc à la place de la division de `blep()`.
- La **maquette** n'a pas l'onde MASK : la capture `01-osc.png` montre 4 ondes. Le dessin de MASK est à décider.
- Toujours rien de branché ni de compilé : ni Docker ni toolchain. Place en flash non mesurée.
- Restent ouverts depuis la session précédente : le pop-up REC, la couleur de REC, le geste pour effacer la
  boucle, l'écran de l'arpégiateur, ACC et SLD.

### Prochaine étape
1. Installer l'environnement de build (Docker Desktop, `./setup_mac.sh`), brancher TOXIC (n°14), mesurer la flash
   et le CPU sur la cible, MASK en priorité.
2. Ajouter l'onde MASK à la maquette (page OSC).
3. Coder l'interface (`sfx_app.c`), séquenceur compris.

## Session du 2026-12-21 (séquenceur)

Huitième session : **conception et validation des écrans du séquenceur**, mise à jour des docs (ce qui
était dépassé est retiré) et de l'« Objectif final » de `CLAUDE.md`. Décision pour la suite : la
**synthèse bitmask** deviendra une forme d'onde de TOXIC. Aucun code du firmware n'a été modifié.

### Fait
- **État vérifié en début de session** : dépôt propre, à jour avec GitHub, sous-modules en place.
- **Séquenceur** :
  - relevé du manuel du FM-1 (p. 5, 9-11 : 16 pas, 16 motifs, CHAIN, REC, PLAY/STOP) et du séquenceur
    de Felucca (`seq.c`, `ui_*.c` : 64 pas, enregistrement en direct calé sur les pas, pas à pas, TIE,
    ACC, SLD, LEN DIV SWING GATE, sauvegarde dans le projet) ;
  - 4 écrans dessinés dans la maquette (rangée « Séquenceur ») : STEP en lecture, STEP en
    enregistrement pas à pas, SEQ (réglages), pop-up REC ;
  - retouches demandées : le cadre autour du pas réglé devient un **tiret violet** ; DIV est retirée
    (un pas = 1/16, fixe) ; LEN ne prend que **8, 16, 32 ou 64** pas.
- **Docs** :
  - `docs/interface/README.md` : section « Séquenceur » (boutons SEQ, PLAY/STOP, REC ; pages STEP et
    SEQ ; LEDs des touches ; points ouverts). Tableaux OSC, MOD et FILT alignés sur
    `docs/sfx-structure.md` § 3 (RATIO, INDEX, OFF, OPEN, DELAY / REL, TYPE, ACCNT, ALGO) ;
  - `docs/charte-graphique.md` : section « Séquenceur » (en-tête, cadre d'état PLAY / STOP / REC,
    repères de page, grille, tiret, vue des 64 pas, couleurs, tailles natives) ; boutons SEQ, PLAY/STOP, REC ;
  - `docs/produits/README.md` : séquenceur et arpégiateur d'usine, écarts avec nos choix ;
  - captures : `docs/interface/img/10-seq-step.png`, `11-seq-step-rec.png`, `12-seq-reglages.png`,
    `13-popup-rec.png` (rendues avec Chrome sans fenêtre depuis la maquette) ;
  - **dépassé, retiré** : « SCL » renommé **SEL** (charte, doc d'interface, `sfx-structure.md`, note de
    la maquette) ; presets retirés (SCREAM, BANSHEE, SALE) enlevés de l'accueil et du pop-up de la
    maquette, captures `00-accueil.png` et `09-popup-preset.png` regénérées (identiques sinon) ; mention
    « README reste à mettre à jour » de `sfx-structure.md`.
- **`CLAUDE.md`** : « Objectif final » réécrit (accord de l'utilisateur) : TOXIC seul, une seule piste,
  interface `sfx_app.c` façon FMini, banque de presets, séquenceur de Felucca ; plan et points
  d'attention à jour (LFO sur le PAN, SLICER). Tableau des skills : « mode » remplacé par « étage » ou
  « preset », `fm2_render` par `sfx_render`. L'emplacement n°14 n'y est plus cité.

### Décisions
- Pages **STEP** et **SEQ** validées (détail dans la charte et la doc d'interface). Séquenceur d'une
  seule piste, celle de TOXIC, sur le moteur de Felucca. LEN max **64** : aller au-delà changerait le
  format des sauvegardes (refusé).
- **Synthèse bitmask** (inspirée du Kodamo MASK1 EX MK2) : ce sera **une forme d'onde de plus dans l'OSC
  de TOXIC**, pas un moteur à part. Algorithme à nous, sans reprendre de code ni de sons.
- **Numéro de moteur** : la case n°14 (ADPCM, non compilé chez nous) est libre ; TOXIC pourra la
  prendre. À fixer une fois pour toutes au branchement.
- Le dépôt est **Felucca** (FMini n'est qu'un modèle) : pas de moteur Minimoog à retirer. Garder ou
  retirer les 13 moteurs de Felucca se décidera au branchement, avec la taille mesurée par le build ;
  un moteur retiré laisse une case vide à son numéro (comme DIGITAL, n°1).

### Pas fini / pas vérifié
- Pop-up REC **non validé** ; couleur de REC (rose de la charte ou rouge hors charte) à décider.
- À décider : geste pour **effacer la boucle**, écran de l'**arpégiateur**, garder ou non ACC et SLD.
- Les 9 écrans validés de la maquette ne sont toujours pas passés aux tailles natives (charte § 2) ;
  ceux du séquenceur, si.
- Toujours rien de branché ni de compilé : ni Docker ni toolchain. Place en flash et CPU non mesurés.

### Prochaine étape
1. **Session suivante : la synthèse bitmask** dans TOXIC : lire la documentation publique de Kodamo
   sur le principe, écrire notre algorithme (entiers, petites tables de masques), l'écouter avec
   `proto/`, faire quelques presets.
2. Installer l'environnement de build, brancher TOXIC (n°14), mesurer la flash et le CPU.
3. Coder l'interface (`sfx_app.c`), séquenceur compris.

## Session du 2026-12-21 (tri des sons)

Septième session : **le tri des sons de TOXIC est fait**, en 7 tours d'écoute. Le résultat est une **première
version validée : 29 presets**. Le moteur a reçu deux petits ajouts (DELAY, MOD OPEN), pour le son décrit par
l'utilisateur. Le manuel officiel du FM-1 est rangé dans le dépôt. Le moteur n'est toujours pas branché dans le
firmware.

### Fait
- **Manuel du FM-1** :
  - `docs/produits/FM-1-manual.pdf`, copié à la main par l'utilisateur : macOS bloque l'accès de Claude au
    dossier Téléchargements ;
  - `docs/produits/README.md` : notes de lecture avec les pages. On y trouve le clavier (F3 à G5 sans octave),
    les gestes d'usine (OCT + ALGORITHM = transposition, SAVE et HOME maintenus), les effets d'usine (chorus,
    phaser, LFO S&H) et les écarts avec nos choix (le bouton s'appelle **SEL**, pas « SCL » comme dans la charte).
- **`CLAUDE.md`** : nouvelle règle, vérifier `docs/produits/` avant tout développement, en citant la page. Le
  dossier est ajouté à l'organisation du dépôt.
- **Page d'écoute `proto/ecoute.py`** :
  - bug corrigé : la barre fixe du bas recouvrait les sons et les lecteurs natifs ne se lançaient pas
    toujours ;
  - maintenant : des boutons ▶ faits maison et une barre placée à la fin de la page. Testé dans le navigateur
    intégré ;
  - la spec de la page change à chaque tour (`id` toxic-2026-12-21 à -21f) ; elle contient aujourd'hui le
    7e tour.
- **Tri des sons, 7 tours** (choix rendus par l'utilisateur, puis appliqués) :
  1. 25 sons triés.
  2. Retouche par les seuls réglages de METAL, SEC, VOWEL, CRUSH, PING et WAH, tous gardés au tour suivant.
     Les variantes d'ACID avaient toutes les réglages d'ACID HI ; chacune a maintenant les siens.
  3. SALE, puis SCREAM, puis BANSHEE sont retirés.
  4. Son décrit par l'utilisateur, en plusieurs tours : « strident, notes répétées vite, note criarde tenue,
     puis un sweep rapide vers plus aigu ». Précisé ensuite : **la note tient pendant l'appui, le sweep part au
     lâcher**. Le découpage (SLICER) faisait « trop de vibration », d'où des versions plus douces ou sans.
- **Moteur `firmware/src/eng_sfx.c`** :
  - **DELAY** (l'ancien octet libre du patch, `mod_delay`) : MOD attend de 0 à ~3,8 s ; **à fond = REL**, MOD
    part quand la touche est lâchée (`v->gate` à 0) ;
  - **MOD OPEN** : comme RISE, mais c'est le filtre qui monte (+48 unités), pas la note ;
  - coût : calculés une fois par bloc, négligeables. Mémoire : +32 octets dans `sfx_part_t` ;
  - presets ajoutés : WAH UP, WAH OPEN, REL UP, REL CRI, REL ZAP, REL OPEN.
- **Prototype `proto/sfx_wav.c`** :
  - phrases LENT, TENU et LÂCHER, choisies selon le patch ;
  - imitation du SLICER (GATE 1/32 à 140 BPM, avec sa profondeur) pour WAH UP, WAH OPEN et REL OPEN ;
  - table `VARIANTS` : un preset rendu avec un autre SLICER ou retouché à la volée (`tweak`), pour essayer avant
    d'écrire le preset. Il reste REL OPEN LÉGER.
- **`docs/sfx-structure.md`** :
  - § 2 réécrit : une seule chaîne, et ce que chaque type de son en fait (familles A à G : FM, cris, acid,
    variantes, FX de hauteur, bruit, sweeps) ;
  - pour chaque famille : un schéma, l'explication et les réglages de chaque preset, en unités parlantes.
    Valeurs contrôlées contre les tables du moteur ;
  - mis à jour aussi : l'état en tête, la ligne DELAY / OPEN du § 3 et le § 5.
- **Vérifications à chaque tour** :
  - les 17 sons gardés depuis le début, CRI et ACID HI compris, sont **identiques à l'octet près** aux WAV de
    référence (`build/proto/ref/avant-tri/`) ;
  - REL UP, REL CRI et REL ZAP sont identiques aux essais validés ;
  - aucune voix ne dépasse `VOICE_FS`, et les sanitizers sont restés muets.

### Décisions
- Première version de TOXIC validée : 29 presets. Familles et réglages au § 2 de `docs/sfx-structure.md`.
- **Retirés** : SALE, SCREAM, BANSHEE. **REL OPEN** est gardé avec le SLICER complet (DEPTH 100 %) ou léger
  (40 %) ; la version sans découpage est retirée.
- Noms des nouveaux presets : proposés par Claude (REL CRI, REL ZAP…). L'utilisateur peut les changer.
- Les notes répétées viennent du **SLICER de la piste**, pas du moteur. Un preset ne peut pas encore emporter
  son réglage de SLICER : c'est à décider avec l'interface (réglage à la main, ou ajout au format des presets,
  à valider).
- L'utilisateur dit que ce n'est « pas exactement ce qu'il avait en tête » pour le sweep au lâcher. Il
  s'arrête là pour une première version : quelques algos changeront plus tard.

### Pas fini / pas vérifié
- **Le moteur n'est pas branché dans le firmware.** Ni `./build.sh` ni `tests/run_tests.sh` n'ont tourné : il
  n'y a toujours ni Docker ni la toolchain. Le coût CPU et la place en flash ne sont pas mesurés sur le pi32v2.
- Les 6 sons gardés au 2e tour (METAL, SEC, VOWEL, CRUSH, PING, WAH) n'ont pas été revérifiés à l'octet après
  les ajouts au moteur. Leurs réglages n'ont pas changé, et les ajouts sont sans effet quand ils ne servent pas.
- Erreur corrigée en cours de session : PITCH avance par pas de 24/63 de demi-ton. SEC (76) = +4 demi-tons et
  METAL (52) = −4, et non une octave comme Claude l'avait d'abord écrit. Les commentaires sont corrigés, mais
  le son n'a pas changé : l'utilisateur ne s'est pas prononcé sur une vraie octave.
- `CLAUDE.md` (« Objectif final » : SFX à 10 modes, emplacement 14) et `docs/interface/README.md` (une maquette
  montre encore SCREAM) sont dépassés. Pas modifiés sans accord.
- `ecoute.html` n'a pas été essayé sur Windows. Les choix de l'utilisateur sont dans `tmp_docs/` (ignoré par git).

### Prochaine étape
1. Installer l'environnement de build (Docker Desktop, puis `./setup_mac.sh`).
2. Brancher TOXIC dans le firmware : `engines.c`, emplacement, noms, `ENG_VCOST`, `tests/target_budget.py`…
   Mesurer le CPU (pire cas) et la place en flash.
3. Mettre à jour `CLAUDE.md` (objectif final) et `docs/interface/README.md`. Puis coder les écrans
   (`sfx_app.c`), en prévoyant le réglage du SLICER et DELAY / REL dans la page MOD.
4. Plus tard : retoucher certains algos (sweep au lâcher plus proche de l'idée de départ).

## Session du 2026-12-18

Sixième session : **le moteur est écrit**, en entiers, sur la structure fixe de `docs/sfx-structure.md`
(validée par l'utilisateur), puis **renommé TOXIC**. Il n'est toujours pas branché dans le firmware.

### Fait
- **WAV de référence régénérés** sur l'ancien moteur, avant toute modification :
  - `build/proto/ref/` : CRI et ACID HI ;
  - `build/proto/ref/ancien/` : tous les anciens presets.
- **`firmware/src/eng_sfx.c` réécrit** (la spécification est en tête du fichier) :
  - **chaîne fixe** : OSC (SAW, SQR, FM, NOISE) → MIX (onde, bruit) → FILTRE (LP acid, BP cri, HP nouveau)
    → DRIVE → (PING, filtre doux) → RING → ROUGH → sortie ;
  - **chaque étage est une boucle sur le bloc de 32 échantillons**, sans test à l'intérieur. Le chemin est
    choisi une fois par bloc, et un étage réglé à 0 est sauté. Le signal passe d'un étage à l'autre par
    `sfx_part_t.buf`, un tampon par piste ;
  - **EDIT** : E0..E3 = CUT RESO ENV DECAY (aussi les potards HOME), E4..E7 = SCOOP ROUGH AMNT SPEED ;
  - **patch de 16 octets par piste** (`sfx_patch_t`) :
    - l'interface l'écrit avec `sfx_patch_write` ou `sfx_patch_poke`, puis augmente un compteur ;
    - le hook `block` le recopie au début de chaque bloc ;
    - les valeurs sont bornées à la copie ;
    - la section critique est `SFX_CRIT_BEGIN/END`, à définir en `fm1_irq_off/on` dans le firmware ;
  - **MOD** : DROP, RISE, SIREN, RAND, avec AMNT, SPEED et SHAPE (formules dans le fichier) ;
  - **FM** : l'indice suit l'enveloppe du filtre (ENV, DECAY) et la vélocité (ACCNT) ; le feedback est retiré ;
  - presets : les anciens sont réécrits, **RATCHET est retiré**. Nouveaux presets de démonstration : LASER,
    SIREN, BLIPS, RISER, HISS. Il y a un patch par preset (`SFX_PATCHES[]`, au même rang). 26 presets au total.
- **`proto/sfx_wav.c`** :
  - charge le patch de chaque preset et appelle le hook `block` ;
  - remet la mémoire de la piste à zéro à chaque preset ;
  - choisit la phrase selon le patch : FM → arpège, BP → cris, MOD ou bruit → notes longues (nouvelle phrase
    FX), sinon acid.
- **Vérification « même son »** : CRI et ACID HI sont **identiques à l'octet près**, ainsi que tous les
  anciens presets, sauf BELL et METAL (FM sans feedback, voulu). Les sanitizers sont restés muets, et aucune
  voix ne dépasse `VOICE_FS`.
- **Coût CPU** mesuré sur le Mac (arm64, instructions par échantillon et par voix, 8 voix tenues ; banc dans
  le dossier temporaire de la session) :

  | Preset | Ancien | Nouveau |
  |---|---|---|
  | CRI | 84 | 94 |
  | ACID HI | 82 | 93 |
  | Variantes | 115 à 171 | 93 à 153 |
  | FM (BELL, METAL) | 41 | 110 (passe maintenant par le filtre LP) |
  | **Pire cas** (FM, bruit, COMB, RING, ROUGH, MOD RAND, SCOOP) | — | **231** |

  Pour comparer, le moteur le plus cher de Felucca coûte 309.
- **Mémoire** : `sfx_part_t` fait 8 764 octets sur 12 888 (il reste ~4,1 Kio). Le patch côté interface
  prend 80 octets de RAM.
- **Renommé TOXIC** :
  - nom affiché (`.name`), commentaire en tête de `eng_sfx.c`, titre et note dans `docs/sfx-structure.md` ;
  - le fichier `eng_sfx.c`, `proto/sfx_*` et les noms internes `sfx_` gardent l'ancien nom.
- **`docs/sfx-structure.md`** : état « validée et codée », ordre des réglages EDIT.
- **Outil d'écoute et de décision `proto/ecoute.py`** (nouveau) :
  - il écrit `build/proto/ecoute.html` : **un seul fichier autonome** (~15 Mo, les WAV sont dedans), qui
    s'ouvre dans n'importe quel navigateur, sur le Mac comme sur un PC Windows, sans serveur ;
  - pour chaque son : un lecteur, l'ancienne version pour comparer (BELL, METAL), les boutons GARDER,
    À RETRAVAILLER et RETIRER, et un commentaire ;
  - les choix restent dans le navigateur ; « Copier mes choix » donne le texte à coller dans la conversation ;
  - le contenu de la page vient de `SPEC` dans le script, ou d'un JSON (`--spec`) : c'est ce qu'on change pour
    chaque nouvelle décision. Testé dans le navigateur intégré (lecture, choix, compteur).
  - L'essai précédent (serveur local et `.claude/launch.json`) a été abandonné et supprimé.

### Décisions
- Nom du moteur : **TOXIC** (l'utilisateur l'a choisi parmi STRIX, ZINZIN, GREMLIN, FRELON, CRISSE et TOXIC).
- Ordre des réglages EDIT, et ALGO **sans effet en BP et HP** (première version) : choix de Claude,
  **pas encore confirmés** par l'utilisateur.
- BP : ACCNT n'agit pas (la vélocité est déjà dans le calcul de SCRCH, gardé pour CRI). HP : l'enveloppe
  fait monter la fréquence, comme en LP.
- Pas d'optimisation des étages pour l'instant (+10 instructions sur CRI et ACID HI) : simple d'abord.

### Pas fini / pas vérifié
- **Les sons ne sont pas encore écoutés.** L'utilisateur fera le tri (ce qu'il aime ou pas) dans une
  prochaine session.
- **Le moteur n'est pas branché dans le firmware** (`engines.c`, emplacement, noms, `ENG_VCOST`…). Ni
  `./build.sh` ni `tests/run_tests.sh` n'ont tourné : il n'y a toujours ni Docker ni la toolchain.
- Le coût est mesuré sur le Mac seulement, pas sur le pi32v2.
- `docs/interface/README.md` et `CLAUDE.md` (« Objectif final », 10 modes, nom SFX) sont à mettre à jour.
- `ecoute.html` n'a pas été essayé sur Windows.

### Prochaine étape
1. Ouvrir `build/proto/ecoute.html`, faire le tri des sons, puis coller « Copier mes choix » dans la conversation.
2. Régler les presets retenus. Puis valider l'ordre des réglages EDIT et la règle « ALGO en LP seulement ».
3. Installer l'environnement de build, brancher TOXIC dans le firmware, puis coder les écrans (`sfx_app.c`).

## Session du 2026-12-18

Cinquième session : au départ, il s'agissait de mettre en place les écrans dans le firmware. Comme
les pages OSC, MOD, MIX et FILT demandent plus de réglages que le moteur SFX n'en a, on a d'abord
défini la **structure du moteur SFX**. Aucun code du firmware n'a été modifié : la session a produit
la conception, des mesures et du ménage.

### Fait
- **Décisions sur les écrans** (pas encore codés) :
  - base Felucca, avec une interface complète `sfx_app.c` branchée comme FMini (`UI_INPUT`,
    `UI_LEDS`, `UI_DRAW`) ;
  - tailles natives de Tiny5 appliquées (proposition T1 de la charte § 2) ;
  - pop-up de preset **assombri seul** dans un premier temps (le flou viendra plus tard).
- **Étude de FMini** (clone de la session 3 dans le dossier temporaire) : comment il range plus de
  8 réglages. Il garde 8 valeurs EDIT et ajoute un **patch de 32 octets par piste**, que l'interruption
  audio recopie au début d'un bloc quand un compteur a changé (sans verrou). Le patch est rangé dans la
  place du patch FM6 des projets et des presets.
- **`docs/sfx-structure.md`** (nouveau) : proposition de structure fixe pour SFX.
  - Chaîne d'une voix : OSC → MIX (bruit) → FILTRE (LP / BP / HP) → DRIVE → RING → ROUGH → AMPLI.
  - Commandes : MOD (hauteur), enveloppe du filtre, enveloppe de volume.
  - Puis la piste de Felucca : INSERT CRUSH → PAN / SPREAD → envois DELAY et REVERB, en parallèle.
  - Réglages page par page, et ce qui est rangé où (EDIT, patch, réglages de Felucca).
  - Ordre fixe, et l'idée d'un réglage ROUTE pour plus tard.
  - Variantes d'ACID, et § 7 « contrôle de cohérence ».
- **4 schémas SVG** dans `docs/img/sfx/` : chaîne d'une voix, chaîne de la piste, les deux
  enveloppes d'une note, passage du patch de l'écran au son. Rendu vérifié dans Chrome headless.
- **Contrôle avec les 4 skills** (architecture, chaîne, temps réel, mémoire) :
  - coût CPU des presets actuels mesuré sur le Mac (banc d'essai dans le dossier temporaire de la
    session, 8 notes tenues, instructions par échantillon) : METAL 37 par voix, CRI 79, ACID HI 80,
    variantes de 113 à 179 (COMB) ;
  - pour comparer, le moteur le plus cher de Felucca coûte 309 (`ENG_VCOST`) ;
  - `sizeof(sfx_part_t)` = 8 260 octets sur 12 888 ; `preset_t` = 32 octets sur le Mac.
- **`README.md`** : lien vers `docs/sfx-structure.md`.
- **Ménage** :
  - tout `build/` supprimé (69 Mo d'anciens WAV et d'essais rejetés, non versionnés) ;
  - `firmware/src/eng_fm2.c`, `proto/fm2_run.sh`, `proto/fm2_wav.c` et `docs/felucca-1.0.png` retirés ;
  - `CLAUDE.md` décrit maintenant le prototype SFX à la place du prototype FM2.
- **`CLAUDE.md`** :
  - nouvelle section « Git : ne jamais commiter ni pousser » ;
  - format des messages de commit `[TYPE] Sujet // Description` ;
  - à chaque « fin de session », proposition d'un commit adapté.

### Décisions
- **Option B : la structure d'abord**, les écrans ensuite.
- Structure à 8 pages : OSC, MOD, MIX, FILT, ENV, LFO, FX, PRST. Validée comme **première
  version** ; l'utilisateur n'avait pas encore tout relu en détail.
- Un **preset = une combinaison de tous les réglages des pages**. Il n'y a plus de MODE, et pas de
  nombre fixe de presets par algo. La banque vise toujours ~200 presets.
- Variantes d'ACID : **RATCH retirée**. On garde WOW, GROWL, VOWEL, CRUSH, SING, PING, WAH et COMB,
  qui deviennent les valeurs du réglage **ALGO** de la page FILT. RING devient le potard RING du MIX.
- Le nom du réglage est **ALGO** (CHAR était trop obscur). Ne pas le confondre avec le potard ALGO,
  qui change le réglage souligné par SELECT.
- **Afficher l'algo du preset** à l'écran (idée de l'utilisateur) : où et comment, à décider avec
  les écrans, car c'est un changement de la charte.
- METAL perd son feedback FM : avec WAVE = FM, l'enveloppe du filtre fait aussi descendre l'indice.
- **CRI et ACID HI** doivent rester identiques à l'octet près (comparaison des WAV avant et après).
- Format de commit `REMOVED` ajouté par Claude, pas encore confirmé par l'utilisateur.

### Pas fini / pas vérifié
- **Le nouveau moteur n'est pas écrit** : `eng_sfx.c` contient toujours les 13 modes, et il n'est
  pas branché dans le firmware (`engines.c` ne l'inclut pas).
- **Pas d'environnement de build sur ce Mac** : ni Docker ni la toolchain JieLi. Le firmware ne se
  construit pas, et la place restante en flash (~568 Kio) n'est pas mesurée. Il faut installer
  Docker Desktop puis lancer `./setup_mac.sh` avant de coder les écrans. Le moteur, lui, se travaille
  dans le prototype Mac.
- Points du § 7 à respecter en codant le moteur :
  - choisir le chemin de calcul **une fois par bloc**. La boucle commune des variantes actuelles teste
    le mode à chaque échantillon : WOW coûte 113 contre 80 pour ACID ;
  - l'état d'une voix ne tient pas dans `voice_t` (3 phases et 8 cases). Le surplus ira dans
    `sfx_part_t`, environ 400 octets ;
  - le pire cas estimé (~200 à 230 instructions par voix) est à mesurer sur le vrai moteur.
- Les WAV de référence de CRI et d'ACID HI ont été supprimés avec `build/`. Il faut les régénérer
  depuis le moteur commité **avant** de modifier `eng_sfx.c`.
- Le banc d'essai CPU (`bench.c`) est dans le dossier temporaire de la session : il peut disparaître.
- `CLAUDE.md` reste en partie dépassé : « Objectif final » (4 parties, emplacement 14, 10 modes) et
  tableau des skills (« MODE + 7 »). Une mise à jour est à valider avec l'utilisateur.

### Prochaine étape
1. Régénérer les WAV de référence (CRI, ACID HI) avec `proto/sfx_run.sh` sur le moteur actuel.
2. Écrire le nouveau moteur SFX dans `eng_sfx.c` : patch, pages, ALGO, chemin choisi par bloc.
   Puis vérifier CRI et ACID HI à l'octet près, mesurer le CPU et livrer les WAV à écouter.
3. Ensuite : installer l'environnement de build, puis coder les écrans (`sfx_app.c`).

## Session du 2026-12-18

Quatrième session : **validation des écrans** de la maquette (couleurs, potards, carrousel des
presets, pop-up de changement de preset, tailles de texte). Aucun code du firmware n'a été modifié.
Toutes les décisions sont rassemblées dans **`docs/charte-graphique.md`**, réécrit en document de
référence.

### Fait
- **Violet secondaire** : 3 essais (A `#6A3BFF`, B `#8A2BE2`, C `#4F46FF`) ; **B validé**.
  - Il est appliqué aux 9 écrans : début des dégradés, numéro du preset, pistes des potards,
    séparateurs, bordures inactives.
  - Ses deux nuances sombres sont précalculées : `#421468` et `#561A89`.
- **Potards et barres de niveau en dégradé** (validé) : du violet secondaire au violet principal, au
  bout de l'arc, quelle que soit la valeur.
- **Carrousel de l'accueil** retravaillé en plusieurs tours :
  - j'ai retiré la ligne « 042 #ACID » : le numéro est maintenant devant chaque nom ;
  - 5 lignes visibles ;
  - preset sélectionné **entre accolades `{ }` en violet principal** (essais rejetés : barre
    verticale, cadre, soulignement, numéro lumineux, crochets, accolade fine, version à 3 lignes) ;
  - plus de marge autour des voisins ;
  - **plus de flèches ▲ ▼ ni de barre du bas** : elles ne servaient qu'à la maquette.
- **Bug corrigé** : le texte d'un voisin changeait de taille une ligne sur deux pendant le
  défilement. Cause : Tiny5 est une police pixel, nette seulement aux multiples de 8 px (maquette ×2 :
  16 / 32 / 48). Elle était en 22 px. Le carrousel a maintenant 3 tailles fixes : grand, moyen
  (voisins directs), petit (les suivants).
- **Pop-up de changement de preset** (validé : version **assombrie + floutée**). Quand on tourne
  PRESETS sur une page :
  - le son change tout de suite et la page reste affichée ;
  - un pop-up de 3 lignes (précédent, `{ actuel }`, suivant) s'affiche 1 s ;
  - comportement repris de FMini (`fmini_app.c`, `fa_pp_draw`), vérifié dans son code (clone
    temporaire de https://github.com/ruppert/fmini-1).
- **Tailles de texte** : essais T1, T2 et T3, avec une simulation de l'écran réel 240 × 240.
  - T3 (10 / 12 px sans lissage) est rejeté : le `W` sort bancal.
  - Une option d'agrandissement « pixel par pixel » a été comparée, mais n'est pas retenue.
  - **Décision : uniquement des tailles natives de Tiny5 (8 / 16 / 24 px réels), sans lissage.
    Valeurs sous les potards en 16 px natif.**
- Doc :
  - `docs/charte-graphique.md` réécrit en référence complète ;
  - `docs/interface/README.md` : carrousel et pop-up ;
  - captures `docs/interface/img/00` à `08` refaites ;
  - nouvelle capture `09-popup-preset.png`.

### Décisions
- Violet secondaire **`#8A2BE2`** (B).
- Carrousel : numéro + nom ; accolades de la police Tiny5 (pas la version dessinée plus fine) ;
  5 lignes ; 3 tailles fixes ; pas de flèches.
- Pop-up preset : 3 lignes, 1 s, fond **assombri + flou**.
- **Tailles de texte : natives seulement (8 / 16 / 24 px réels)**, Tiny5 dessinée **sans lissage** ;
  valeurs sous les potards **16 px**.

### Pas fini / pas vérifié
- **Rien n'est commité.** Fichiers modifiés :
  - `docs/charte-graphique.md` ;
  - `docs/interface/README.md` ;
  - `docs/interface/img/00-accueil.png` à `08-prst.png` ;
  - `docs/interface/img/09-popup-preset.png` (nouveau) ;
  - `JOURNAL.md`.

  Message proposé :
  `[MODIFIED] docs // Interface validée : violet secondaire, potards en dégradé, carrousel à accolades, pop-up preset, tailles natives Tiny5`
- **Maquette pas encore à jour des tailles natives** : les 9 écrans montrent encore des textes en
  12 et 13 px réels (24 / 26 maquette).
  - À trancher avec l'utilisateur, proposition dans la charte § 2 :
    - noms des potards, boutons d'onde, onglet actif et tag → 8 px ;
    - voisins directs du carrousel et du pop-up → 16 px (au lieu de 12).
  - La planche d'essai « Tailles T3 » est encore sur le canevas : à retirer.
- Le flou derrière le pop-up reste à concevoir dans le firmware : il dessine par bandes, sans image
  complète de l'écran (`gfx.c`). Repli possible : fond assombri seul.
- `tools/gen_aa_font.py` ne sait faire que des polices lissées : il faudra une option « sans
  lissage » pour Tiny5.
- Les scripts qui génèrent et rendent les écrans sont dans le dossier temporaire de la session, et
  peuvent disparaître :
  - `restyle.py` (couleurs et dégradés) ;
  - `render2.py` (rendu des artboards en PNG, y compris la simulation 240 × 240).

  À ranger dans `tools/` si l'on veut les garder.

### Prochaine étape
1. Valider les tailles restantes (§ 2 de la charte), puis les appliquer aux 9 écrans et au pop-up ;
   refaire les captures.
2. Passer à la **configuration des presets** (prévu par l'utilisateur après la validation des
   écrans), puis les étapes de la session précédente : réglages définitifs de SFX, mise à jour de
   `CLAUDE.md`, passage sur la base FMini.

## Session du 2026-12-18

Troisième session : **changement de direction** du projet, et conception de l'interface (charte
graphique, maquette, README). Aucun code du firmware n'a été modifié.

### Fait
- **Étude de FMini-1** (Guilherme Ruppert, https://github.com/ruppert/fmini-1, v2.6.0, GPL-3.0),
  téléchargé dans le dossier temporaire de la session et comparé à notre Felucca 1.8.4. C'est un fork de
  Felucca qui ajoute :
  - un moteur Minimoog (`eng_fmini.c`) ;
  - une banque de 200 presets en flash (`fmini_bank.c`, `fmini_rec.c`) ;
  - deux interfaces : `ui_fmini.c`, un panneau dans l'UI Felucca, et `fmini_app.c`, une interface
    complète (3 200 lignes) qui remplace celle de Felucca, où seule la piste 1 joue.

  L'interface se branche dans `main.c` par trois fonctions : `UI_INPUT`, `UI_LEDS` et `UI_DRAW`.
- **Charte graphique** : `docs/charte-graphique.md`.
  - Couleurs : fond `#080104`, violet `#CB00F5`, glow `#BC13FE`, plus des variantes ; valeurs RGB565
    pour l'écran.
  - Police : **Tiny5**.
  - **Psychollapse** en dégradé vertical `#6A3BFF` → `#E040FB`.
  - Carrousel vertical des presets, 8 pages et correspondance des boutons.
- **Maquette de l'écran** (artifact privé) : https://claude.ai/artifact/QwyzjcEMejYhMW2vEQ7QrF.
  Elle montre l'accueil et 8 pages : OSC, MOD, MIX, FILT, ENV, LFO, FX, PRST. L'accueil est interactif :
  les flèches ▲ ▼ imitent le potard PRESETS.
- **README de l'interface** : `docs/interface/README.md`, avec 9 captures PNG dans
  `docs/interface/img/` (480 × 480, échelle ×2), faites avec Chrome en mode headless depuis la maquette.
  Le `README.md` principal y renvoie par une courte section « Ce fork ».

### Décisions
- **Nouvelle direction** : un firmware **uniquement SFX**, avec une interface complète à son propre
  visuel et une banque d'environ 200 presets. Jouer SFX, WHEEL et VOICE en même temps n'est **plus**
  l'objectif.
- **Base de départ : FMini**. Le moteur FMINI sera remplacé par SFX. Le code de l'interface Minimoog
  (`fmini_app.c`, `ui_fmini.c`, `fmini_splash.h`, presets FMINI) sera **retiré**, par étapes avec un build
  après chacune, pour gagner de la place. On garde la plomberie : écran, son, flash et banque de presets.
  On garde aussi la boîte à outils de dessin, qui sera beaucoup modifiée.
- **Police Tiny5** (pixel fine, licence OFL). Les essais Inter Tight et Silkscreen sont abandonnés. La
  police d'Elektron n'est pas libre : on ne peut pas l'utiliser.
- **Boutons** (validés) :
  - HOME = accueil ;
  - SCL = OSC, puis MOD ;
  - EDIT = MIX, puis FILT ;
  - ENV, LFO et FX ouvrent la page du même nom ;
  - GLO = PRST (le FM-1 n'a pas de bouton PRESET) ;
  - SAVE = enregistrer le preset.

  PRESETS change de preset ; SELECT passe d'un réglage à l'autre, puis d'une page à la suivante.
- Les « modes » de SFX deviendraient des **familles de presets**, réalisées par une structure fixe de
  synthé : OSC → MOD → MIX → FILT → ENV / LFO → FX. Ce n'est qu'une proposition, pas encore validée.

### Pas fini / pas vérifié
- **Rien n'est commité** (l'utilisateur s'en occupe). Fichiers de cette session :
  - `README.md` (modifié) ;
  - `docs/charte-graphique.md`, `docs/interface/README.md` et `docs/interface/img/*.png` (nouveaux) ;
  - `JOURNAL.md`.

  Message proposé : `[ADD] docs // Interface SFX : charte graphique, boutons, pages et captures d'écran`.
- `firmware/src/eng_sfx.c` et `proto/sfx_wav.c` étaient **déjà modifiés au début de la session**, avec
  des variantes d'ACID : 13 modes au lieu de 3. Ils n'ont pas été touchés pendant la session, et ces
  modifications ne sont pas décrites dans le journal du 2026-12-15.
- **`CLAUDE.md` est en partie dépassé** : il faut que l'utilisateur en valide une nouvelle version.
  - « Objectif final » : 4 parties en même temps, emplacement 14, 10 modes.
  - « Organisation du dépôt » : base Felucca, pas FMini.
- Les **réglages des pages** de la maquette ne sont qu'une première proposition.
- Les scripts qui génèrent la maquette et les captures sont dans le dossier temporaire de la session : ils
  peuvent disparaître. Pour refaire les captures après un changement de la maquette, il faudra les
  réécrire (ou les ranger dans `tools/`).
- Le dépôt n'est pas encore passé sur la base FMini : aucun clone, aucune fusion.
- Le carrousel n'a pas été vu en mouvement (seulement capturé au repos).

### Prochaine étape
1. Fixer la **liste définitive des réglages de SFX**, page par page : rôle, plage et unité de chaque
   potard. Vérifier que les sons existants (CRI, ACID HI, METAL…) s'expriment tous avec ces réglages.
2. Mettre à jour `CLAUDE.md` selon la nouvelle direction.
3. Décider comment passer sur la base FMini (nouveau dépôt ou fusion), puis remplacer FMINI par SFX et
   écrire `sfx_app.c`.

## Session du 2026-12-15

Deuxième session : le moteur n°14 devient `SFX` (avec MODE) ; recherche à l'écoute d'un son court,
strident, « qui crie » ; deux modes gardés (SCRCH et ACID) en plus de METAL.

### Fait
- **Moteur `SFX`** créé : `firmware/src/eng_sfx.c` (étape 1 du plan). Paramètre MODE (EDIT 1) et hook
  `desc` : les 7 autres potards changent de nom selon le mode. Contrainte de Felucca respectée : pour un
  même slot, tous les modes ont la même plage (0..127) et le même défaut. **Pas branché dans le firmware.**
  - **METAL** (mode 0) : l'ancien FM2, porteuse fixée à 1 (CARR retiré), RATIO sur 0..127 (8 crans par
    rapport), FINE centré sur 64. Presets gardés : BELL, METAL (E.PIANO et FM BASS retirés).
  - **SCRCH** (mode 1) : scie polyBLEP (avec « scoop » d'attaque) -> SVF de Simper très résonant
    (passe-bande + 1/4 passe-bas), ouvert jusqu'à FILT par une enveloppe rapide puis refermé ->
    `softclip` -> rugosité (tremblement d'amplitude et vibrato à ~70 Hz, rythme un peu aléatoire,
    courbe renforcée en haut de ROUGH). Presets : SCREAM, SHRIEK, BANSHEE, STRIDENT, SEC, **CRI**, SALE.
  - **ACID** (mode 2) : scie ou carrée -> passe-bas 4 pôles (deux SVF en série, le 1er très résonant,
    Q jusqu'à ~21) ouvert à chaque note par une enveloppe à décroissance rapide (+ accent par la
    vélocité) -> saturation. Presets : ACID, ACID SQR, **ACID HI**.
- **Prototype** : `proto/sfx_wav.c` + `proto/sfx_run.sh` (copie adaptée du prototype FM2) -> 
  `build/proto/sfx/*.wav` et `sfx_tous.wav`. Phrase jouée selon le mode (arpège pour METAL, coups aigus
  pour SCRCH, riff acid en doubles croches à 140 BPM pour ACID). Sanitizers sans erreur, aucune voix
  au-dessus de `VOICE_FS`, rien ne sature.
- Mesures faites en Python sur les WAV (pas de numpy sur la machine : filtres et DFT écrits à la main) :
  part d'énergie 2-4 kHz du cri (de 10 % au premier essai à ~60 %), durée des notes, crête du filtre
  ACID qui plonge à chaque note (ACID HI : 8,8 -> 3,8 kHz en 80 ms).

### Décisions
- **Ce que l'utilisateur appelle « cri »** : une sonorité **acid, bien aiguë, stridente** (précisé en fin
  de session), pas un cri humain. ACID HI est le plus proche de son idée ; à garder tel quel.
- **CRI (v1) est gardé tel quel** : sustain 70, release 45, ROUGH 127. Il ne doit plus changer
  (vérifié à l'octet près après chaque modification du moteur).
- Essais **rejetés** (retirés du moteur ; copies dans `build/proto/`, non versionné, peut disparaître) :
  sous-harmonique sur CRI (`cri_v1/`), mode SIREN à vibrato qui grandit pendant la tenue (`siren_v1/`),
  mode HURLE = cri + 2e crête + vibration retardée de 0,5 s (`hurle_v1/`), variantes d'ACID HI
  (plus aigu, plus sec, plus sifflant, plus sale, grand sweep).
- Ordre et noms des modes **provisoires** (METAL, SCRCH, ACID) : à figer avant le branchement dans le
  firmware (l'index du mode sera stocké dans les sauvegardes). La liste des 10 modes de `CLAUDE.md` n'a
  pas été mise à jour (SCRCH ~ SCREECH n°9 ; ACID n'y figure pas).
- Repliement accepté pour SCRCH et ACID (saturation sans suréchantillonnage : bruitages agressifs).

### Pas fini / pas vérifié
- **Rien n'est commité.** Fichiers à commiter : `firmware/src/eng_sfx.c`, `proto/sfx_wav.c`,
  `proto/sfx_run.sh`, `JOURNAL.md`. Message proposé :
  `[ADD] SFX // Moteur SFX (MODE) : METAL (ex-FM2), SCRCH (cri), ACID ; 12 presets ; prototype WAV`
- `firmware/src/eng_fm2.c` et `proto/fm2_*` sont toujours là mais ne servent plus : à supprimer ou non
  (décision de l'utilisateur).
- Build firmware et `tests/run_tests.sh` : **jamais lancés** (outillage pas installé). Coût CPU non mesuré
  sur la machine (sur le papier : SCRCH ~ FM2, ACID un peu plus cher : deux SVF).
- Le prototype n'applique ni la vélocité au volume (accents d'ACID seulement dans le filtre) ni le glide.
- Les libellés du hook `desc` (MODE, RATIO à 128 noms, WAVE…) n'ont pas été vus sur l'écran (ni émulateur
  ni FM-1).

### Prochaine étape
Continuer à chercher le son acid aigu et strident à partir d'ACID HI (demander à l'utilisateur ce qui lui
manque avant de proposer, plutôt qu'enchaîner des variantes) ; puis, quand quelques modes plaisent,
figer l'ordre des modes et brancher SFX dans le firmware (emplacement 14) pour tester dans l'émulateur.

## Session du 2026-12-10

Première session : découverte du dépôt, choix de l'objectif, prototype d'un premier moteur,
skills de décision. (Session poursuivie après un premier « fin de session » : entrée mise à jour.)

### Fait
- **Exploration du dépôt** (fork de Felucca 1.8.4) et carte de l'architecture écrite dans
  `CLAUDE.md` : rendu audio, 44,1 kHz, blocs de 32 échantillons, entiers seulement, interface
  `engine_t`, liste des moteurs, touches / potards / écran, flash.
- **Sous-modules récupérés** (`git submodule update --init`) : `firmware/bsp` (couche matérielle)
  et `firmware/engines` (6 moteurs MIT). Ils étaient vides.
- **`setup_mac.sh`** : récupère maintenant les sous-modules et installe fontTools en plus de
  Pillow (requis par `BUILDING.md`). **Pas encore lancé** : à faire sur l'ordi de travail.
- **Moteur FM2** (FM 2 opérateurs, Chowning / J. O. Smith) : `firmware/src/eng_fm2.c`, 8 paramètres
  (RATIO, INDEX, DECAY, SUST, FDBK, CARR, FINE, VEL), 4 presets (E.PIANO, BELL, FM BASS, METAL).
  Calcul en 32 bits uniquement (aucune multiplication 64 bits : plantage connu du CPU,
  `bsp/docs/CPU.md`). **Pas branché dans le firmware** : aucun fichier ne l'inclut encore.
- **Prototype WAV sur le Mac** : `proto/fm2_wav.c` (hôte minimal) et `proto/fm2_run.sh`
  (tables + compilation avec sanitizers + rendu). Sorties dans `build/proto/fm2/` (ignoré par git).
  Vérifié : chaque voix reste sous `VOICE_FS` (24 000), rien ne sature, aucune erreur des
  sanitizers, la brillance baisse après l'attaque (sauf METAL, voulu).
- **`CLAUDE.md`** : section « Objectif final », règle « ni commit ni push par Claude », interdiction
  des multiplications 64 bits dans l'audio, règle de suivi par `JOURNAL.md`.
- **`JOURNAL.md`** créé (ce fichier).
- **Skills de décision** dans `.claude/skills/` (repris de RavenClaude, MIT, notice
  `.claude/THIRD_PARTY_NOTICE.md`) : `choose-audio-dsp-architecture`, `design-signal-processing-chain`,
  `implement-and-optimize-realtime-audio` (audio), `verify-real-time`, `budget-memory` (embarqué).
  Leurs références copiées dans `.claude/knowledge/`, `.claude/templates/`, `.claude/scripts/`
  (« §3 » = `knowledge/embedded-iot-house-opinions.md`, extrait) ; `verify-real-time` et
  `budget-memory` ont une section « Reference files » ajoutée. Tous les liens vérifiés.
  **`CLAUDE.md`, section « Skills de décision »** : utiliser ces skills pour toute décision sur
  les moteurs / le firmware, avec un tableau qui les adapte au FM-1 (entiers, pas de float ni de
  dénormaux, pas de plugin ni de PDC, pas de SIMD, limites mémoire de `app.ld`, échéance de
  l'interruption audio ~2,9 ms) ; les règles FM-1 l'emportent sur les références génériques.
- **`.gitignore`** : `tmp_docs/` ignoré (dossier RavenClaude, ~10 000 fichiers, source des skills).

### Décisions
- **Objectif** : un FM-1 pour l'ambiance des lives (tekno, surtout mental) : bruitages stridents
  et aigus, sons métalliques.
- **Approche** : un seul moteur `SFX` à l'emplacement n°14 (celui d'ADPCM, désactivé par défaut),
  avec un potard MODE à 10 positions (METAL, LASER, SIREN, RISER, BLIPS, GLITCH, RING, LARSEN,
  SCREECH, DRONE) ; détail dans `CLAUDE.md`, « Objectif final ». FM2 deviendra le mode METAL.
  Orgue et voix : moteurs existants WHEEL et VOICE sur d'autres parties, avec des presets métalliques.
- **Méthode** : un mode à la fois, mis au point en WAV sur le Mac avant de toucher au firmware.
- **Git** : Claude ne commite et ne pousse jamais. Le commit fait par erreur en début de session
  (`d9bc0b1`) a été annulé (`git reset HEAD~1`), fichiers conservés.

### Pas fini / pas vérifié
- **Git** : l'utilisateur a commité et poussé `775132b` (`CLAUDE.md`, `JOURNAL.md`, `setup_mac.sh`,
  `eng_fm2.c`, `proto/`). **Pas encore commité** : `.claude/` (skills), `.gitignore`, et les
  dernières modifications de `CLAUDE.md` (skills) et de `JOURNAL.md`.
- Sur le nouvel ordi : `git submodule update --init` (ou `./setup_mac.sh`, qui le fait).
- Le build firmware (`./build.sh`) et `tests/run_tests.sh` n'ont **jamais tourné** (outillage non installé).
- L'écoute du WAV FM2 par l'utilisateur n'a pas encore donné de retour.
- FM-1 pas encore reçu : ID de la puce flash inconnu (à lire avec `python3 tools/fm1_install.py --info`,
  doit valoir `0x856014` ou `0xB36014`).
- Pan automatique (LFO sur le pan) : existence non vérifiée.

### Prochaine étape
Relire « Skills de décision » dans `CLAUDE.md` et s'appuyer sur les skills pour les choix de conception.
Étape 1 du plan : transformer FM2 en moteur `SFX` avec le paramètre MODE (FM2 = mode 1 METAL),
en gardant le prototype WAV pour écouter ; puis ajouter le mode 2 (LASER).
