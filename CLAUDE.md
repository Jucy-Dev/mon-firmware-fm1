# CLAUDE.md — Firmware FM-1 (fork de Felucca)

## Le projet

Firmware personnel pour le synthétiseur **M-VAVE FM-1**, forké de
[Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita, licence GPL-3.0-only).

- Matériel : SoC JieLi AC79 (cœur pi32v2), puce flash SPI externe, clavier,
  potards, petit écran, sortie audio, USB (MIDI + mise à jour).
- Objectif : créer mes propres moteurs sonores (couche DSP) et ma propre
  interface (couche application), en réutilisant le bas niveau de Felucca.
- Développeur : expérimenté en apps mobiles (Swift/Kotlin), débutant en C
  embarqué et en DSP. **Explique tes choix** quand tu touches à du temps réel,
  de la mémoire ou du DSP, et propose des solutions simples avant les solutions
  optimisées.
- Machine de dev : macOS (Docker Desktop requis, voir plus bas).

## Objectif final

Un FM-1 qui gère **l'ambiance de mes lives**, à côté de ma boîte à rythmes. Je compose de la
**tekno**, surtout de la **mental** : beaucoup de petits bruits stridents et aigus, placés à
gauche et à droite, des FX, des sons métalliques (orgue, voix, métal).

Approche retenue : **un seul nouveau moteur, `SFX`, à l'emplacement n°14** (réservé à ADPCM,
désactivé par défaut), avec un paramètre **MODE à 10 positions** : chaque mode est un algorithme
différent. Les 7 autres paramètres changent de sens selon le mode (hook `desc` de `engine_t`,
comme le MODE du moteur NOISE ; principe d'un macro-oscillateur à la Plaits).
Les 4 parties du FM-1 jouent en même temps : SFX sur une partie, et les moteurs existants
(WHEEL pour l'orgue, VOICE pour la voix) avec des presets métalliques sur les autres.

| # | Mode | Le son | Réglages envisagés |
|---|---|---|---|
| 1 | METAL | FM 2 opérateurs (le prototype FM2) : cloches, métal inharmonique | rapport, indice, decay, feedback |
| 2 | LASER | chute de hauteur très rapide : zaps, « piou » | hauteur de départ, vitesse de chute, forme d'onde |
| 3 | SIREN | hauteur qui oscille : alarme, sirène | vitesse, profondeur, forme du mouvement |
| 4 | RISER | montée longue de bruit et de ton, avant un drop | durée, hauteur d'arrivée, part de bruit |
| 5 | BLIPS | bips aléatoires robotiques (hauteur tirée au hasard en rythme) | vitesse, étendue, durée d'un bip |
| 6 | GLITCH | bruit haché, saccades, son numérique cassé | taille des morceaux, bitcrush, chaos |
| 7 | RING | deux ondes multipliées : métallique, robotique | rapport, désaccord, mélange |
| 8 | LARSEN | résonance qui siffle, entretenue par du bruit | hauteur, résonance, instabilité |
| 9 | SCREECH | onde agressive + filtre très résonant + distorsion : cris stridents | filtre, résonance, saturation |
| 10 | DRONE | ondes désaccordées qui bougent lentement : fond d'ambiance | désaccord, mouvement, brillance |

La liste peut évoluer (modes remplacés, renommés, réordonnés) : c'est moi qui décide.

Plan :
1. Transformer le prototype FM2 en moteur `SFX` avec MODE ; FM2 devient le mode 1 (METAL).
2. Ajouter **un mode à la fois** : écrire, écouter le WAV (`proto/`), ajuster, puis le suivant.
3. Quand quelques modes me plaisent : brancher SFX dans le firmware (emplacement 14), tester
   dans l'émulateur navigateur, puis sur le FM-1.

Points d'attention :
- **Live** : surveiller le coût CPU de chaque mode (un mode trop gourmand fait couper des voix).
- **Sons très aigus** : le repliement (aliasing) au-delà de 22 050 Hz est à décider mode par mode
  (à éviter pour un son propre, parfois voulu pour un bruitage agressif).
- **Gauche / droite** : chaque voix est mono ; le placement vient du PAN et du SPREAD de la
  partie. Vérifier si un pan automatique (LFO sur le pan) existe, sinon l'envisager plus tard.

Prototype sur le Mac (sans toolchain ni Docker) : `proto/sfx_run.sh` compile
`proto/sfx_wav.c` avec le moteur `firmware/src/eng_sfx.c` et écrit `build/proto/sfx/*.wav`.

## Organisation du dépôt (héritée de Felucca)

- `firmware/src/` : application (moteurs, UI, séquenceur, presets)
- `firmware/bsp/` : couche matérielle (sous-module felucca-bsp, MPL-2.0) — **zone sensible**
  (`chip/` : SoC, flash, USB, 2e cœur, ISR ; `boards/fm1/` : audio, touches, ADC, LCD).
  `firmware/hal/` ne contient que `fm1_uart.h` (prioritaire sur le bsp au build).
- `firmware/engines/` : 6 moteurs (sous-module Felucca-Engines, MIT) : ANALOG, PHASE,
  LOFI, TRIO, WHEEL, NOISE + `dsp.c` et `felucca_engine.h`
- `firmware/loader/` : loader de mise à jour (OTA) — **ne pas modifier**
- `tools/` : script de build, générateurs, création du paquet, installeur
- `web/` : installeur web et émulateur navigateur (`web/emu/`)
- `tests/` : tests exécutés sur la machine de build (dont « golden hashes » audio)
- `docs/produits/` : documentations produit (manuel officiel du FM-1), à consulter avant un dev
- `assets/`, `docs/`, `LICENSES/`, `BUILDING.md`, `CONTRIBUTING.md`, `LICENSING.md`

Après un clone : `git submodule update --init` (sinon `bsp/` et `engines/` sont vides).

**Build « unity »** : seul `firmware/src/felucca.c` est compilé ; il `#include` tous les
autres `.c` (`tools/build.py`). Pas de liste de sources à maintenir.

### Carte de l'architecture (relevée sur Felucca 1.8.4)

- **Rendu audio** : interruption I2S/DMA `isr_alnk0` (`bsp/chip/fm1_isr.S`, priorité 3) →
  `fm1_alnk0_irq()` (`src/audio.c`) → `audio_block()` → `mix_block()` (`src/fx.c`) :
  `events_block` (touches, séquenceur, MIDI, `seq.c`) → `mix_part()` ×4 parties →
  `track_render()` (`src/voice.c`) → `engine->render()` par voix → effets → `master_out`
  (DC block, limiteur, softclip). TIMER5 (10 kHz, priorité 4, `timer5.c`) scanne les
  touches et le MIDI. 2e cœur optionnel (MENU > SYSTEM > 2ND CORE, off par défaut) :
  rend une partie des pistes (`fx.c` `mix_split`/`c1_parts`, résultat bit-identique).
- **Fréquence / buffers** : 44 100 Hz nominal (réel 24 MHz/544 = 44 117,6 Hz).
  Double buffer DMA de 2 × `HALF_FRAMES`=128 trames (~2,9 ms), rendu par blocs de
  `CTL`=32 échantillons (taux de contrôle). `NVOICE`=8 voix partagées par les 4 parties.
  Surcharge (> 85 % deux fois de suite) → voix coupées (`shed_voice`, `audio.c`).
- **Format** : **entier uniquement, pas de float**. Voix et parties en `int32_t` à
  l'échelle Q15 (une voix crête à `VOICE_FS`=24000), enveloppes Q24. Voix → partie :
  **mono** (le `render` *ajoute* dans `out[]`) ; mix et sortie : **stéréo** entrelacée
  L,R int32 (Q15 `<<7`, 24 bits). Voir `docs/signed-audio-arithmetic.md` (pas de `<<`
  sur un négatif, phases en `uint32_t`). Piège CPU : multiplications 64 bits `noinline`
  dans les boucles chaudes (`bsp/docs/CPU.md`).
- **Moteurs** : interface `engine_t` (`engines/src/felucca_engine.h` : `name`, `edit[8]`,
  `presets`, `poly`, `note_on`, `render`, hooks optionnels). Registre `ENGINES[]` dans
  `src/engines.c` (**ajout en fin seulement** : l'index est stocké dans les sauvegardes).
  Modèle simple : `src/eng_formant.c`. Ajouter un moteur = include dans `engines.c`,
  `ENGINES[]` + `ENGINE_ORDER[]`, `NENGINES` (`core.h`), `ENG_VCOST[]` (`fx.c`), noms
  (`params.c` `N_ENGNAME`, `ui_graph.c` `eng_abbr`, `icons.c`), limite `LY_ENG_KEYS`
  (`ui_layer.c`), `FUNCS` de `tests/target_budget.py`, `web/EDITOR_PROTOCOL.md`.
  `tests/regress.c` et l'émulateur web le prennent en compte automatiquement.
- **Touches / potards / écran** : `bsp/boards/fm1/fm1_input.h` (41 touches, 7 encodeurs,
  `fm1_input_tick()` depuis TIMER5) ; ADC volume/batterie `bsp/boards/fm1/fm1_adc.h`
  lu par `src/master.c` ; LCD ST7789V : `bsp/boards/fm1/fm1_lcd_hw.h` + `src/lcd.c`,
  dessin `gfx.c`/`ui_draw.c`/`ui_graph.c`. Boucle principale `src/main.c` (~60 fps).
  UI → audio : l'UI écrit `trk[].p[]`/`song.g[]`, lissage côté moteur ; changements
  multi-champs sous `fm1_irq_off()` ; changement de moteur via `eng_req`.
- **Flash** : pilote `bsp/chip/fm1_flash.h` (fonctions en RAM, IRQ coupées ; JEDEC 0x9F
  via `fl_jedec_ram`). Détection : `src/project.c` `persist_boot()` — si l'ID n'est ni
  `0x856014` ni `0xB36014`, mode RAM seule (rien n'est sauvegardé). Couches :
  `storage_hw.c` (bas niveau) → `storage.c` (copies A/B + CRC, carte des adresses) →
  `project.c`, `upreset.c`, `up_fm6.c`… appelés depuis la boucle principale uniquement.

## Build (macOS)

Prérequis : Python 3 + Pillow + fontTools, Docker Desktop (Rosetta sur Apple Silicon).
La toolchain JieLi n'existe qu'en Linux x86-64 : `build.sh` la lance dans un
conteneur `linux/amd64` `debian:bookworm-slim`. Le dépôt doit rester sous `/Users`.

Installation complète en une commande : `./setup_mac.sh` (ou `./setup_mac.sh --no-build`).
Détail des étapes manuelles :

```sh
tools/get_toolchain.sh            # installe la toolchain dans ~/.jieli/toolchain
git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 <url Gitee du SDK AC79> ~/fw-AC79_AIoT_SDK
./build.sh                        # -> build/felucca.bin, build/loader/ota.bin, build/felucca.fwsc
tests/run_tests.sh                # toujours après un build
```

Variables utiles : `JIELI_TOOLCHAIN`, `AC79_SDK`.
Flags : `FELUCCA_FLASH=1` (sauvegardes en flash), `FELUCCA_OTA=1`,
`FELUCCA_CDC=1` (console série USB, pratique pour déboguer).

Après un changement de son **voulu** : `GOLDEN_UPDATE=1 sh tests/run_tests.sh`.
Après un changement de coût CPU voulu : `BUDGET_UPDATE=1`.
Ne jamais mettre à jour les golden hashes ou budgets pour « faire passer » un
test sans m'expliquer pourquoi la différence est normale.

## Installation sur le FM-1

```sh
python3 tools/fm1_install.py --info                  # infos sur le FM-1 branché
python3 tools/fm1_install.py build/felucca.fwsc      # installe le paquet
```

Ou via une page web locale (Chrome/Edge) :
`python3 web/make_site.py build/felucca.fwsc dev /tmp/felucca-site`
puis `python3 -m http.server 8000` dans ce dossier et ouvrir `http://localhost:8000`.

**Ne lance jamais une installation sur le FM-1 toi-même.** Prépare la commande,
je la lance. Retour arrière : « Return to official V15 » dans l'installeur, ou
OCT− maintenu à l'allumage pour le mode de secours USB.

## Règles de code — TEMPS RÉEL (non négociables)

Dans le rendu audio et tout ce qu'il appelle :
- **Aucune allocation** (`malloc`, `calloc`, `new`, VLA). Toute la mémoire est
  statique ou allouée au démarrage.
- **Aucune attente** : pas de lecture/écriture flash, pas d'accès écran, pas
  d'USB, pas de `printf`, pas de mutex bloquant, pas de boucle d'attente.
- **Coût borné et prévisible** : pas de boucle dont la durée dépend de données
  externes. Préférer les tables précalculées aux `sinf`/`expf`/`powf` par échantillon.
- Communication UI → audio : variables simples (`volatile`) ou petites files
  sans verrou. Le rendu audio lit, l'UI écrit. Lisser les paramètres (pas de
  saut brusque = pas de clic).
- Toujours borner/saturer la sortie (pas de dépassement d'entier, pas de NaN).
- Pas de `double` dans le chemin audio sauf justification.
- **Pas de multiplication 64 bits** (`(int64_t)a * b`) dans les boucles audio : sur le pi32v2,
  au milieu de lectures 16 bits, elles font planter le CPU (`bsp/docs/CPU.md`). Calculer en
  32 bits, ou isoler la multiplication dans une fonction `noinline`.

## Règles — FLASH et compatibilité matérielle

Il existe deux puces flash selon le lot de fabrication :
- `0x856014` : ancienne flash
- `0xB36014` : nouvelle flash

- **Ne modifie pas** le code de la flash, du loader, ni le format des
  sauvegardes sans me le demander explicitement et m'expliquer le risque.
- Tout changement touchant la sauvegarde doit rester compatible avec les deux
  puces. Avant de déclarer une version « prête », la checklist suivante doit
  être faite à la main :
  1. Sauvegarder un preset, couper complètement l'alimentation, rallumer : le preset est là.
  2. Réinstaller une autre version par-dessus (ou le V15 officiel) : ça fonctionne.
  3. Si possible, tester sur les deux types de flash.
- Ne jamais écrire dans la flash depuis le rendu audio.

## Style de code

- C (comme Felucca), C99/C11. Suivre le style existant du fichier modifié.
- Noms explicites, fonctions courtes, commentaires qui expliquent le *pourquoi*
  (surtout pour le DSP : formule, unité, plage de valeurs).
- Un nouveau moteur = son propre fichier dans `firmware/src/`, sur le modèle
  d'un moteur existant simple.
- Pas de nouvelle dépendance sans en parler. Vérifier la licence de tout code
  repris (GPL-3.0 compatible ; MIT/Apache OK). Le code Mutable Instruments
  (MIT) est une bonne référence, mais ne jamais utiliser le nom
  « Mutable Instruments » dans le projet.

## Git : ne jamais commiter ni pousser

**Ne push jamais, ne commit jamais : je m'en occupe.** Cela vaut aussi pour `git commit --amend`,
`git tag`, `git merge`, `git rebase` et `git stash`. Tu peux lire l'état du dépôt (`git status`,
`git diff`, `git log`), et `git rm` / `git mv` pour retirer ou déplacer un fichier quand je le
demande.

**Format de mes messages de commit** : `[TYPE] Sujet // Description`
- `TYPE` : `ADDED` (ajout), `MODIFIED` (modification), `REMOVED` (retrait) ;
- `Sujet` : la zone touchée, courte (`SFX`, `docs`, `Docs & Moteur`, `Page, Home & Presets`…) ;
- `Description` : en français, ce qui a changé, plusieurs points séparés par des virgules.

Exemple : `[MODIFIED] docs // Interface validée : violet secondaire, potards en dégradé, carrousel à accolades`

## Façon de travailler

1. Avant de coder : lis les fichiers concernés et résume ton plan en quelques lignes.
   **Avant tout développement**, vérifie aussi ce que disent les documentations produit de
   `docs/produits/` (dont `FM-1-manual.pdf`, le manuel officiel du FM-1) sur la zone touchée :
   fonctionnement d'origine, touches, écrans, réglages. Cite la page consultée dans le plan, et
   signale tout écart entre ce qu'on développe et le comportement décrit par le manuel.
2. Petits changements, un sujet à la fois. À la fin d'une étape, liste les fichiers modifiés et
   propose un message de commit (format ci-dessous).
3. Après chaque changement : `./build.sh` puis `tests/run_tests.sh`.
4. Tester d'abord dans l'émulateur / la version web quand c'est possible,
   ensuite seulement sur le FM-1.
5. Si un build échoue, lis l'erreur en entier avant de modifier quoi que ce soit.
6. Signale toute augmentation notable de l'usage CPU ou mémoire.

## Skills de décision (`.claude/skills/`)

Pour toute décision de conception d'un moteur ou d'un mode (et plus largement du firmware),
**utilise ces skills** pour structurer le raisonnement, **en les adaptant au FM-1** : ils sont
écrits pour du DSP générique (plugins desktop, JUCE, float, latence hôte). Ce qui est déjà fixé
par le matériel et Felucca n'est pas à re-décider ; dis-le simplement dans la réponse.

| Skill | Quand | Adaptation au FM-1 |
|---|---|---|
| `choose-audio-dsp-architecture` | choix d'algorithme pour un moteur ou un mode | **Déjà fixé** : embarqué bare-metal, sortie I2S par DMA ; 44,1 kHz ; blocs de `CTL`=32 dans un double buffer de 2 × 128 trames (~2,9 ms) ; **entiers uniquement** (Q15/Q24, pas de float, donc pas de dénormaux) ; « framework » = l'interface `engine_t` de Felucca ; pas de plugin, pas d'hôte, pas de PDC. **Reste à décider** : domaine temporel (presque toujours : IIR, oscillateurs, délais) ; la FFT est à éviter par voix (coût) ; contre le repliement, préférer polyBLEP / ondes limitées en bande / tables plutôt que le suréchantillonnage, trop cher ici, et décider mode par mode si le repliement est voulu (bruitages). |
| `design-signal-processing-chain` | ordre des étapes dans un mode, paramètres | La chaîne **autour** du moteur est fixe : voix (mono) → partie (`track_dist`, insert, slicer, PAN/SPREAD, envois) → bus d'effets → `master_out` (limiteur, softclip). Concevoir la chaîne **dans** `render()` : 8 paramètres max (MODE + 7), plages et unités, lissage (calcul par bloc + rampe sur le bloc, comme `fm2_render`), crête d'une voix ≤ `VOICE_FS` (24 000). Fréquence fixée au build (`FS`) : pas de changement à chaud, mais ne pas coder 44 100 en dur. Pas de fichier `templates/` : écrire la spec en commentaire en tête du fichier du moteur. |
| `implement-and-optimize-realtime-audio` | écrire ou optimiser le `render()` d'un mode, le mesurer | Pas de `prepareToPlay` : la mémoire est statique ou dans `engine_t.mem` (zéro au changement de moteur). Pas de dénormaux (entiers) : l'étape « flush-to-zero » est sans objet, mais vérifier les débordements (bornes, `clamp`, sanitizers du prototype). Paramètres : l'UI écrit `t->p[]`, le moteur lit une fois par bloc et fait une rampe sur le bloc (pas d'atomics ni de FIFO). Pas de SIMD (pi32v2, ni NEON ni CMSIS-DSP) : optimiser par tables, calcul par bloc plutôt que par échantillon, pas de division par échantillon, pas de 64 bits. **Null test** = les golden hashes de `tests/regress.c` (firmware) et la comparaison des WAV du prototype avant / après ; mesures (spectre, crête, brillance) sur les WAV de `proto/` avec Python. |
| `verify-real-time` | coût CPU, risque de coupure en live | Chemin critique : l'interruption audio `fm1_alnk0_irq()` (`audio.c`), échéance = un demi-buffer (128 trames, ~2,9 ms), préemptée par TIMER5 (priorité 4). Pire cas : **8 voix du mode le plus cher**, sur les 4 parties. Au-delà de 85 % deux fois de suite, des voix sont coupées (`shed_voice`). Mesures : `tests/regress.c` (`cpu_baseline.txt`), `tests/target_budget.py` (boucles du binaire), `ENG_VCOST[]` (`fx.c`) ; sur la machine, compteur de cycles `bsp/chip/fm1_perf.h` (non vérifié sur matériel). Règles : section « TEMPS RÉEL » ci-dessus (pas d'allocation, pas d'attente, coût borné, pas de 64 bits). |
| `budget-memory` | nouveau mode, tables, mémoire d'état | Limites (`firmware/app.ld`) : code en flash `XIP` 0x8DFBC (~568 Kio, vérifié par `tools/build.py` : « image exceeds the app slot ») ; `RAM` 72 Kio ; `POOL` 360 Kio (gros buffers, dont la mémoire d'état des moteurs : `ENG_MEM_PART` par partie, `engine_t.mem`) ; `RAMTEXT` 24 Kio. Pas de tas (`malloc`) dans le firmware. Les données sauvegardées occupent la flash à partir de 0x97000 (`storage.c`) : **ne pas y toucher**. Mesurer sur `build/felucca.bin` et la sortie de `build.sh` ; signaler la marge restante après chaque mode. |

Les fichiers de référence des skills sont dans `.claude/` (repris de RavenClaude, MIT, voir
`.claude/THIRD_PARTY_NOTICE.md`) : `knowledge/` (arbres de décision audio et embarqué, patterns
DSP, « §3 » = `embedded-iot-house-opinions.md`), `templates/` (spec DSP, checklist temps réel
audio, budget mémoire), `scripts/embedded_iot_calc.py` (calcul de marge mémoire).
Ces références sont génériques : **en cas de désaccord, le tableau ci-dessus et les règles de
ce fichier l'emportent** (FM-1 : entier, pas de float ni de dénormaux, pas de plugin ni de PDC,
pas de suréchantillonnage par défaut). Les agents nommés (`audio-dsp-architect`,
`dsp-implementation-engineer`…) n'existent pas ici : c'est l'agent principal qui applique les skills.

## Suivi entre les sessions : `JOURNAL.md`

- **Au début de chaque nouvelle session**, avant toute autre chose : lis la section
  « Derniers changements » de `JOURNAL.md` (à la racine du dépôt) et vérifie l'état réel
  (`git status`, fichiers cités) avant de reprendre le travail.
- **Quand je dis « fin de session »** : écris dans `JOURNAL.md` le compte rendu de tout ce qui a
  été fait pendant la session, en tête du fichier, sous le titre
  `## Derniers changements — <date>`. Le titre de l'entrée précédente devient
  `## Session du <date>` : une seule entrée porte « Derniers changements ».
  Contenu : ce qui a été fait et pourquoi, les fichiers créés ou modifiés, les décisions
  prises, ce qui n'est pas fini ou pas vérifié, et la prochaine étape prévue.
  Ensuite, **propose-moi un commit adapté aux changements de la session** : la liste des fichiers
  à commiter (journal compris) et un message au format `[TYPE] Sujet // Description` (section
  « Git » plus haut). Ne commite pas toi-même.

## Références DSP (s'appuyer dessus plutôt que d'improviser)

Quand tu implémentes un oscillateur, un filtre, une enveloppe, de la FM ou un
effet, base-toi sur ces sources et **cite dans un commentaire** la source
utilisée (livre + chapitre, ou fichier du dépôt). Si une formule ne vient pas
de ces références, dis-le explicitement.

- **The Scientist and Engineer's Guide to DSP** — Steven W. Smith (gratuit)
  http://www.dspguide.com/pdfbook.htm
  (miroir : https://www.analog.com/en/resources/technical-books/scientist_engineers_guide.html)
  Bases : échantillonnage, convolution, filtres numériques (ch. 14 à 22), audio.
- **Livres en ligne de Julius O. Smith III (CCRMA, Stanford)** (gratuits)
  https://ccrma.stanford.edu/~jos/index.html
  - Introduction to Digital Filters with Audio Applications : https://ccrma.stanford.edu/~jos/filters/
  - Physical Audio Signal Processing (modélisation physique) : https://ccrma.stanford.edu/~jos/pasp/
  - Mathematics of the DFT / Spectral Audio Signal Processing : depuis la page d'index ci-dessus
- **Code Mutable Instruments (Émilie Gillet)** — licence MIT
  https://github.com/pichenettes/eurorack
  - Plaits (macro-oscillateur, moteurs FM/DX7, VA, modélisation) : https://github.com/pichenettes/eurorack/tree/master/plaits
  - `stmlib/dsp/` : briques DSP embarquées (filtres, interpolation, polyBLEP…)
  Référence prioritaire pour du DSP **efficace sur microcontrôleur**. Code repris :
  conserver la notice MIT ; ne jamais utiliser le nom « Mutable Instruments ».
- **Designing Software Synthesizer Plugins in C++**, 2e éd. — Will Pirkle (payant)
  https://www.routledge.com/Designing-Software-Synthesizer-Plugins-in-C-With-Audio-DSP/Pirkle/p/book/9780367510466
  Architecture d'un synthé complet (oscillateurs, EG, LFO, filtres, matrice de modulation).
  Pensé pour plugins desktop : adapter au budget CPU/mémoire du FM-1.

Pour l'architecture et l'API du FM-1 lui-même, la référence reste le code de
ce dépôt (Felucca), puis le SDK officiel https://github.com/m-vave/fm1_open et
la base de connaissances de https://thefirmwarehub.com.

## Licence et crédits

- Le projet reste en **GPL-3.0-only** (obligatoire, car dérivé de Felucca).
- Garder `LICENSE`, `LICENSES/`, `LICENSING.md` et les crédits de Felucca
  (Leo Kuroshita) dans le README.
- Les fichiers du SDK JieLi AC79 (Apache-2.0) ne sont pas versionnés dans ce dépôt.
