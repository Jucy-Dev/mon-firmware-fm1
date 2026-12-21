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
  → Pour nos sons aigus et stridents, il faudra souvent monter d'octave (ou régler la hauteur dans le preset).
- Écran **TFT 1,54"**. 1 potard de volume (300°) et 7 encodeurs sans fin : SELECT, PRESETS,
  ALGORITHM, KNOB 1 à 4.
- 12 boutons : FX, **SEL**, ENV, LFO, EDIT, GLO / HOME, SAVE, ARP, SEQ, PLAY/STOP, REC.
- 8 touches à double fonction (OP1…OP6, PIT, GLO), plus MONO et POLY.
  **D'usine, ces fonctions ne marchent qu'en mode EDIT.**
- Haut-parleur intégré, coupé quand on branche un casque (prise **TRS** conseillée).
  Entrée MIDI jack 3,5 mm, USB-C, MIDI Bluetooth (BLE), batterie de 2000 mAh (12 h).

### Gestes d'usine à connaître (p. 1-2, 8, 11)
- **PRESETS** : le son change tout de suite, et une liste apparaît environ 1 s. Les presets bouclent
  (128 → 001). Notre carrousel et notre pop-up suivent le même principe.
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

### Écarts avec nos décisions (à garder en tête)
- Notre charte (`docs/charte-graphique.md` § 3) écrit **« SCL »** ; sur la façade, le bouton
  s'appelle **SEL**.
- Le potard **ALGORITHM** : d'usine il choisit l'algorithme FM. Chez nous, il change le réglage
  souligné. Le geste **OCT tenu + ALGORITHM = transposition** est à garder ou à décider.
- Les touches OP1…GLO, MONO et POLY : chez nous, leur rôle n'est pas encore décidé.
- Le format des presets d'usine (banques DX7 en SysEx, A/B/C/D) ne nous concerne pas. **Ne pas toucher
  à la sauvegarde** sans accord (règles FLASH de `CLAUDE.md`).
