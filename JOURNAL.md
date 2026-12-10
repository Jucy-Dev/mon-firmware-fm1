# Journal des sessions

Compte rendu de chaque session de travail, la plus récente en premier.
Règles d'écriture et de lecture : voir « Suivi entre les sessions » dans `CLAUDE.md`.
Une seule entrée porte le titre « Derniers changements » : la plus récente.

## Derniers changements — 2026-12-10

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
