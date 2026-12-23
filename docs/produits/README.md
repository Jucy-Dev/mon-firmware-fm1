# Documentations produit

À consulter **avant tout développement** (règle de `CLAUDE.md`, « Façon de travailler »).

| Fichier | Contenu |
|---|---|
| `FM-1-manual.pdf` | Manuel officiel M-VAVE du FM-1, firmware d'usine (révision 2026-08-10). Pages 1 à 15 en anglais, puis la même chose en chinois. **Gardé en local seulement** (`.gitignore` : document du fabricant, soumis au droit d'auteur) ; sur une autre machine, le recopier ici depuis le site de M-VAVE. |

## Notes de lecture du manuel (2026-12-21)

Le manuel décrit le **firmware d'usine** (synthé FM à 6 opérateurs, façon DX7). Notre firmware le
remplace : ce relevé sert à savoir ce que le FM-1 fait d'origine, à garder les gestes connus et à
repérer les écarts. Les numéros de page sont ceux imprimés en bas des pages anglaises.

### Matériel (p. 12-14)
- **27 touches** de piano, avec une LED chacune. Note MIDI = position + 53 + octave × 12 + transposition.
  Sans octave ni transposition, le clavier va d'environ **F3 à G5**.
  → Pour nos sons aigus et stridents, il faudra souvent monter d'octave (ou régler PITCH dans le preset).
- Écran **TFT 1,54"**. 1 potard de volume (300°) et 7 encodeurs sans fin : SELECT, PRESETS,
  ALGORITHM, KNOB 1 à 4.
- 12 boutons : FX, **SEL**, ENV, LFO, EDIT, GLO / HOME, SAVE, ARP, SEQ, PLAY/STOP, REC.
- 8 touches à double fonction (OP1…OP6, PIT, GLO), plus MONO et POLY.
  **D'usine, ces fonctions ne marchent qu'en mode EDIT.**
- Haut-parleur intégré, coupé quand on branche un casque (prise **TRS** conseillée).
  Entrée MIDI jack 3,5 mm, USB-C, MIDI Bluetooth (BLE), batterie de 2000 mAh (12 h).

### Gestes d'usine à connaître (p. 1-2, 8, 11)
- **PRESETS** : le son change tout de suite, et une liste apparaît environ 1 s. Les presets bouclent
  (128 → 001). Nos pop-ups suivent le même principe.
- **ALGORITHM** seul choisit l'un des 32 algorithmes FM, et l'écran montre son schéma environ 1 s.
- **ALGORITHM + OCT− / OCT+ tenu** = transposition (−12 à +12 demi-tons). OCT− et OCT+ ensemble
  remettent l'octave et la transposition à 0.
- LEDs d'octave : éteintes à 0, clignotement lent à ±1, rapide à ±2, allumées à ±3.
- Les pop-ups disparaissent au bout d'environ 1 s.
- **SAVE maintenu** = enregistrer. **HOME maintenu** = Bluetooth marche / arrêt. HOME = écran d'accueil
  (oscilloscope).
- SEQ et ARP ne fonctionnent pas en même temps. PLAY/STOP et REC ne marchent que si SEQ est actif.
- D'usine : 12 voix en POLY. Felucca : `NVOICE` = 8.

### Effets d'usine (p. 3-4, 6)
- Chaîne de **6 effets réordonnables** (SEL + SELECT) : Filter (LP/BP/HP), Reverb (Room/Hall/Plate),
  Delay, Distortion, **Chorus**, **Phaser**.
- LFO d'usine : triangle, dent de scie descendante et montante, carré, sinus, **S&H** (échantillonné-bloqué).
  Il module la hauteur (PMD) et le volume (AMD), avec un délai et une synchro sur la note.
- → Pour des sons d'**ambiance**, le chorus, le phaser et le S&H sont des pistes à étudier. À vérifier
  d'abord : ce que Felucca propose déjà dans `fx.c`.

### Séquenceur et arpégiateur d'usine (p. 5, 9-11)
- SEQ : **16 pas**, **16 motifs** (PATTERN) enchaînables (CHAIN), un preset par motif. Pendant SEQ,
  le potard PRESETS ne fait plus rien.
- REC : chaque note jouée va dans le pas suivant ; on règle la durée d'une note en tournant SELECT.
  PLAY/STOP : lance et arrête. Les touches servent de témoins des pas (allumée = note,
  éteinte = vide, clignotante = pas joué).
- Réglages : STEP (longueur, 1 à 16), RATE, TEMPO 30-300 BPM, GATE 20-100 %, SWING 50-75 %, SYNC
  (horloge MIDI), TRANSPOSE ±24.
- ARP : 7 modes (Up, Down, Inclusive, Exclusive, Random, Order, Repeat), OCTAVE 1-4, LATCH, SYNC.
  **SEQ et ARP ne marchent pas en même temps** (message « Disable SEQ to enter »).

### Écarts avec nos décisions (à garder en tête)
- Le potard **ALGORITHM** choisit l'algo, **comme d'usine**, mais sur l'accueil seulement ; sur une page, il change le réglage choisi par SELECT
  (décidé le 2026-12-23). L'accueil montre l'algo en permanence, avec son animation, au lieu d'un schéma d'une seconde. Le geste **OCT tenu +
  ALGORITHM = transposition** est gardé.
- Les touches **OP1 à OP6, PIT, GLO, MONO et POLY** : comme d'usine, elles n'ont leur 2e rôle qu'avec **EDIT** (ici, maintenu). OP1 à OP6 = pages
  ALGO, MOD, MIX, FILT, ENV, LFO ; PIT = la hauteur ; GLO = PRST ; MONO et POLY = mode de voix. Le bouton GLO ouvre PRST sans EDIT.
- **ARP** : le bouton ouvre la page de l'arpégiateur, puis COMPO (les algos de composition, qui n'existent pas d'usine). Pas de LATCH.
- **Séquenceur** (`docs/interface/README.md`, « Séquenceur ») : on garde celui de Felucca, sur une
  seule piste. Écarts avec l'usine :
  - jusqu'à **64 pas** (LEN 8, 16, 32 ou 64), au lieu de 16 ;
  - **un seul motif**, pas de PATTERN ni de CHAIN ; PRESETS reste actif pendant la lecture ;
  - enregistrement **en direct, calé sur les pas** (REC pendant la lecture), en plus du pas à pas ;
  - tempo 40-240 BPM (usine : 30-300) ; SWING 0-100 % (usine : 50-75 %) ;
  - SEQ ouvre des pages (STEP, SEQ) au lieu d'allumer un mode ; PLAY/STOP et REC marchent sur toutes
    les pages.
- Le format des presets d'usine (banques DX7 en SysEx, A/B/C/D) ne nous concerne pas. **Ne pas toucher
  à la sauvegarde** sans accord (règles FLASH de `CLAUDE.md`).
