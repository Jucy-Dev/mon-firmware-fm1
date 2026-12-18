# Journal des sessions

Compte rendu de chaque session de travail, la plus récente en premier.
Règles d'écriture et de lecture : voir « Suivi entre les sessions » dans `CLAUDE.md`.
Une seule entrée porte le titre « Derniers changements » : la plus récente.

## Derniers changements — 2026-12-18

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
