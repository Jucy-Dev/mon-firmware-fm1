# Charte graphique de l'interface SFX — référence

Document de référence de l'interface du firmware SFX (Psychollapse) : couleurs, police, tailles,
écrans, pop-up et commandes. Il rassemble **toutes les décisions validées** par l'utilisateur.
Toute l'interface (écran du FM-1, maquettes HTML, émulateur) doit le suivre. **Aucune autre couleur,
police ou taille sans accord explicite.**

- Écran : **240 × 240 pixels** (ST7789V), couleurs en **RGB565**.
- Maquette : https://claude.ai/artifact/QwyzjcEMejYhMW2vEQ7QrF (canevas Design, privé). Elle est à
  l'**échelle ×2** (480 × 480) : une taille « maquette » se divise par 2 pour l'écran réel. Dans ce
  document, **les tailles sont en pixels de l'écran réel**, sauf mention « maquette ».
- Captures : `docs/interface/img/` ; description des pages et des boutons : `docs/interface/README.md`.

---

## 1. Couleurs

### Principales (l'identité)

| Rôle | Hex | RGB565 | Rendu réel à l'écran |
|---|---|---|---|
| Fond (base) | `#080104` | `0x0801` (voir § 4) | `#080008` |
| **Violet principal** (accent, « flashy ») | `#CB00F5` | `0xC81E` | `#CE00F7` |
| Violet lumineux (halo / glow) | `#BC13FE` | `0xB89F` | `#BD10FF` |
| **Violet secondaire** (validé le 2026-12-18) | `#8A2BE2` | `0x895C` | `#8B28E6` |

### Nuances

| Rôle | Hex | RGB565 | Rendu réel à l'écran |
|---|---|---|---|
| Rose : tags, soulignés (réglage choisi, onglet actif) | `#E040FB` | `0xE21F` | `#E741FF` |
| Texte | `#FFFFFF` | `0xFFFF` | `#FFFFFF` |
| Texte secondaire (blanc à 75 % sur le fond) | `#C1C0C0` | `0xC618` | `#C6C3C6` |
| Bleu-violet : haut du spectre de l'accueil (et de l'ancien titre « Psychollapse ») | `#6A3BFF` | `0x69DF` | `#6B38FF` |
| Violet secondaire sombre (45 % sur le fond) : séparateurs, bordures des boutons inactifs | `#421468` | `0x40AD` | `#41146A` |
| Violet secondaire moyen (60 % sur le fond) : anneau des potards non sélectionnés | `#561A89` | `0x50D1` | `#52188B` |
| Piste vide des barres de niveau (30 % sur le fond) | `#2F0E47` | `0x2868` | `#290C41` |

### Où va chaque violet

- **Violet principal `#CB00F5`** : formes d'onde et courbes, bout des potards et des barres, cadre du
  bouton actif, **accolades `{ }` du preset sélectionné** (accueil et pop-up), cadre du pop-up.
- **Violet secondaire `#8A2BE2`** : début du dégradé des potards et des barres de niveau (MIX),
  **numéro du preset** (partout), piste des potards (à faible intensité), séparateurs, bordures des
  boutons inactifs.
- **Rose `#E040FB`** : tag du preset (`#ACID`), soulignement du réglage choisi et de l'onglet actif.
- Le **spectre** (et l'ancien titre **Psychollapse**, retiré de l'accueil le 2026-12-21) gardent leur dégradé à eux : `#6A3BFF` (haut) →
  `#CB00F5` (spectre) ou `#E040FB` (titre).

### Potards et barres de niveau en dégradé (validé)

- L'arc du potard part du **violet secondaire** et arrive au **violet principal au bout de l'arc**,
  quelle que soit la valeur (à 80 % : dégradé secondaire → principal sur 80 % du tour).
- Même règle pour les barres de niveau de la page MIX (de gauche à droite).
- Sur l'écran : une table d'environ 24 couleurs précalculées, l'arc dessiné par petits segments.
  Coût négligeable.

---

## 2. Police et tailles de texte

### Tiny5

- **Police : Tiny5** (police pixel, une seule graisse, licence libre OFL), choisie le 2026-12-18.
  Essais abandonnés : Inter Tight, Silkscreen. La police d'Elektron n'est pas libre : interdite.
- Tiny5 est dessinée sur une **grille de 8 pixels** (capitales : 5 pixels de haut). Elle n'est
  **nette qu'aux tailles natives : 8, 16, 24 px** sur l'écran (×1, ×2, ×3).
- **Règle (validée le 2026-12-18) : uniquement des tailles natives.** Entre deux tailles, chaque
  pixel de police vaut 1,25 ou 1,5 pixel d'écran :
  - avec lissage, les lettres bavent (bords gris) ;
  - sans lissage, elles deviennent irrégulières (le `W` = `#.#.#` prend des jambages de 1 et
    2 pixels) ;
  - dans le navigateur, la même ligne change même de taille pendant un défilement.
- **Dessin sans lissage** : sur l'écran, Tiny5 sera tracée pixel allumé / éteint. Le générateur
  actuel (`tools/gen_aa_font.py`) produit des polices lissées 4 bits : il faudra une option
  « sans lissage » (alpha 0 ou 15) pour Tiny5.
- Possibilité gardée en réserve (non retenue) : agrandir Tiny5 **pixel par pixel**, en doublant
  toujours les mêmes lignes (« 8 px + 1 ligne » = capitales de 6 px ; « ×1,5 en hauteur » =
  capitales de 7-8 px). Net et régulier, mais un peu condensé ; dans la maquette, il faudrait
  dessiner ces textes en images.

### Tailles par élément (écran réel ; maquette ×2 entre parenthèses)

| Élément | Taille | État |
|---|---|---|
| **Valeurs sous les potards** | **16 px** (32) | validé le 2026-12-18 (« Tiny5 natif 16 px ») |
| Barre du bas : numéro + nom du preset | 16 px (32) | validé |
| Preset sélectionné (accueil, pop-up) : nom / numéro / accolades | 24 / 16 / 24 px (48 / 32 / 48) | validé |
| Presets voisins directs (±1) du carrousel | 12 px (24) dans la maquette | **à passer en 16 px** (règle native) — à confirmer |
| Presets suivants (±2) du carrousel, et leurs numéros | 8 px (16) | validé |
| Noms des potards, boutons d'onde (SAW / SQR…) | 12 px (24) dans la maquette | **à passer en 8 px** (proposé, T1) — à confirmer |
| Onglets inactifs | 8 px (16) | validé |
| Onglet actif, tag, n° de page (`1/8`) | 12 px (24) dans la maquette | **à passer en 8 px** — à confirmer |

**À faire** (prochaine session) : appliquer ces tailles natives aux 9 écrans de la maquette. Elle
montre encore des 12 et 13 px (valeurs en 13 px).

---

## 3. Écrans

### En-tête et barre du bas (pages)

- En haut, les **8 onglets** : OSC, MOD, MIX, FILT, ENV, LFO, FX, PRST. L'onglet actif est en blanc,
  souligné en rose, avec un halo.
- En bas, séparée par un trait violet secondaire sombre : **numéro** (violet secondaire) + **nom**
  (blanc) + **tag** (rose) du preset, et le numéro de page à droite (`6/8`).

### Potards (4 par page)

- Nom au-dessus. Le réglage choisi par SELECT est **en rose, souligné**.
- Arc en dégradé (§ 1), piste vide en violet secondaire à faible intensité. Anneau intérieur : rose
  pour le réglage choisi, violet secondaire moyen sinon. Aiguille blanche.
- Valeur en blanc en dessous, en **16 px**.

### Accueil (bouton HOME)

De haut en bas :

1. En haut à gauche, **la famille du preset en cours et son nombre de presets** (décidé le
   2026-12-21, à la place du titre « Psychollapse ») : `#CRI - 26 PRESETS`. La famille (`#CRI`) en **16 px,
   violet principal** avec halo ; le reste (`- 26 PRESETS`) en **8 px, blanc** (tout en 16 px ne tient pas à
   côté du tempo). Le tempo passe en 8 px. Le tempo (`140 BPM`) à droite,
   en texte secondaire. (Avant : « Psychollapse » en dégradé vertical `#6A3BFF` → `#E040FB` avec halo.)
2. Le **spectre** du son (95 px de haut, maquette 190), barres en dégradé `#CB00F5` → `#6A3BFF`
   avec halo, trait violet secondaire sombre en dessous.
3. Le **carrousel des presets** (validé le 2026-12-18), sur toute la place restante (115 px) :
   - **5 lignes visibles** : le preset sélectionné au centre, 2 au-dessus et 2 en dessous ;
   - **chaque ligne = numéro (violet secondaire) devant le nom**. Il n'y a plus de ligne
     « 042 #ACID » au-dessus, et le tag n'apparaît pas sur l'accueil ;
   - preset sélectionné : nom blanc en grand, **entre accolades `{ }` en violet principal
     lumineux** (accolades de la police Tiny5, pas plus fines). Numéro et nom sont **centrés
     verticalement** sur la même ligne ;
   - **3 tailles fixes, jamais d'exception** : grand au centre, moyen pour les deux voisins
     directs, petit pour les suivants (§ 2). Un voisin direct n'est jamais plus petit qu'un preset
     plus éloigné ;
   - noms des voisins en texte secondaire (`#C1C0C0`), opacité 90 % (±1) puis 45 % (±2), avec un
     fondu en haut et en bas du carrousel ;
   - **marges** : la ligne du preset sélectionné fait 27 px de haut, les autres 22 px (maquette 54
     et 44), pour que les voisins respirent ;
   - glissement d'environ 0,3 s quand on tourne PRESETS (sur l'écran : quelques images).
4. **Pas de barre du bas ni de flèches** (validé) : les flèches ▲ ▼ ne servaient qu'à la maquette.
   Dans la maquette, cliquer en haut ou en bas du carrousel imite le potard PRESETS.

Essais rejetés : 3 lignes seulement avec un spectre plus grand ; repère du preset en barre
verticale, en cadre arrondi, en soulignement, en numéro lumineux, entre crochets ; accolade dessinée
plus fine (1 pixel).

### Pop-up de changement de preset (validé le 2026-12-18)

- **Quand** : on tourne PRESETS alors qu'on est sur une page (pas l'accueil). Même principe que
  FMini (`fmini_app.c`, `fa_pp_draw`) :
  - **le son change tout de suite** ;
  - la page reste affichée, et sa barre du bas montre déjà le nouveau preset ;
  - le pop-up reste affiché **1 s** après le dernier cran.
- **Contenu** : **3 lignes seulement** (pas 5 comme l'accueil) : preset précédent,
  `{ 043 SHRIEK }` au centre, preset suivant. Mêmes couleurs et mêmes tailles que le carrousel de
  l'accueil.
- **Cadre** : rectangle à coins arrondis (6 px), fond `#080104`, bord d'1 pixel en violet
  principal, halo violet lumineux. Il est centré : 12 px de marge à gauche et à droite, 88 px de
  haut, à partir de y = 75.
- **Fond derrière** : la page est **assombrie (luminosité ÷ 2) et floutée** (variante validée).
  **Décidé le 2026-12-21 : la v1 n'a que l'assombri** ; le flou viendra ensuite, s'il reste du temps.
  Sur le FM-1 :
  - assombrir = diviser chaque pixel par deux, `(c >> 1) & 0x7BEF` en RGB565, ce qui ne coûte
    presque rien ;
  - le firmware n'a pas d'image complète de l'écran en mémoire : il dessine par bandes (`gfx.c`).
    Le flou doit donc lire les pixels des bandes voisines. C'est faisable, puisqu'il n'est calculé
    qu'à l'ouverture, mais il reste à concevoir ;
  - repli possible si le flou est trop compliqué : assombri seul.
- Noms de presets : **8 caractères au plus** (règle du 2026-12-21, respectée par les 193 presets) : ils
  tiennent toujours dans le cadre.

### Pages (8) et boutons

- Pages : OSC, MOD, MIX, FILT, ENV, LFO, FX, PRST (réglages du preset : VOLUME, MODE mono/poly,
  SPREAD = largeur stéréo des voix, TAG). Les réglages de chaque page ne sont qu'une **première
  proposition**.
- **Boutons (validés le 2026-12-18)** :
  - HOME = accueil ;
  - SEL = OSC puis MOD ;
  - EDIT = MIX puis FILT ;
  - ENV, LFO et FX ouvrent la page du même nom ;
  - GLO = PRST (le FM-1 n'a pas de bouton PRESET) ;
  - SAVE = enregistrer le preset ;
  - SEQ = page STEP puis page SEQ ; PLAY/STOP = lancer / arrêter la boucle ; REC = armer
    l'enregistrement (validés le 2026-12-21, voir « Séquenceur » plus bas).
- Potards : KNOB 1 à 4 = les 4 réglages de la page ; PRESETS = changer de preset (carrousel sur
  l'accueil, pop-up ailleurs) ; SELECT = réglage suivant, puis page suivante ; ALGO = modifie le
  réglage choisi.

### Séquenceur : pages STEP et SEQ (validé le 2026-12-21)

Captures : `docs/interface/img/10-seq-step.png` à `12-seq-reglages.png` (`13-popup-rec.png` : pop-up abandonné). Fonctionnement :
`docs/interface/README.md`, « Séquenceur ». Ces écrans suivent **déjà les tailles natives** (§ 2) :
onglets, noms des potards et repères en 8 px, valeurs et preset en 16 px.

- **En-tête** :
  - 2 onglets seulement, **STEP** et **SEQ** (actif : blanc, souligné en rose, halo) ;
  - à droite, l'**état** dans un cadre arrondi : **PLAY** (triangle et cadre en violet principal,
    halo), **STOP** (carré et cadre en violet secondaire sombre, texte secondaire), **REC** (rond et
    cadre en **violet principal, qui clignote** tant qu'on enregistre, ~2 fois par seconde ; décidé le
    2026-12-21 : ni rose ni rouge, pas de pop-up) ;
  - sur STEP, à gauche de l'état, **4 repères** de 8 × 4 px (16 × 8 maquette) : la page de 16 pas
    affichée en violet principal, les autres pages de la boucle en violet secondaire, les pages hors
    de la boucle en `#2F0E47`.
- **Grille de la page STEP** (16 pas, 220 × 75 px ; maquette 440 × 150) :
  - une **barre par note**, placée à sa hauteur, en violet principal avec halo ; une note tenue sur
    plusieurs pas = une seule barre longue ;
  - **accent** = barre plus épaisse (7 px au lieu de 4-5) ; **slide** = pointillé en texte
    secondaire jusqu'à la note suivante ;
  - **pas joué** = colonne en `#2F0E47`, et sa note passe en **blanc** ;
  - séparateurs tous les 4 pas et ligne de base en violet secondaire sombre ; numéros 1, 5, 9, 13
    en dessous, en texte secondaire ;
  - **pas réglé ou enregistré = tiret violet principal** (avec halo) sous la colonne, 3 px de haut.
    Le cadre autour de la colonne a été rejeté (il cachait la grille).
- **Vue des 64 pas de la page SEQ** : 4 rangées de 16 cases de 11 × 13 px (maquette 22 × 26).
  Case **violet principal** = début d'une note ; **violet secondaire** = suite d'une note tenue ;
  `#2F0E47` = pas vide dans la boucle ; case vide à bord `#2F0E47` = hors de la boucle (au-delà de LEN).
- **Potards** : comme les autres pages (§ 3, « Potards »). STEP : STEP, NOTE, LONG, FLAG ; SEQ :
  BPM, LEN, SWING, GATE. LEN ne prend que **8, 16, 32 ou 64** (4 crans). FLAG affiche **NONE**, ACC,
  SLD ou A+S.
- **Barre du bas** : comme les autres pages, numéro de page `1/2` (STEP) ou `2/2` (SEQ).
- **Pop-up REC** : **abandonné** le 2026-12-21 (l'état REC qui clignote suffit).
- **Pop-ups de commande** (décidés le 2026-12-21, même cadre que le pop-up de preset, 1 s) : `{ CLEAR ? }`
  avec une barre de progression en dégradé violet secondaire → principal (REC + PLAY/STOP maintenus
  1 s) ; `{ MONO }` / `{ POLY }` ; `{ TRANSPOSE +5 }` (OCT + ALGO).
- **Pages ARP et SLICE** (décidées et dessinées dans la maquette le 2026-12-21, tailles natives) :
  - **ARP** (bouton ARP) : un seul onglet, état `▶ ON` à droite ; en haut, les notes de l'arpège comme des
    pas (une barre par note, le pas joué en blanc sur une colonne `#2F0E47`, pointillé d'octave) ; MODE,
    RATE, OCT, GATE ; barre du bas `1/1` ;
  - **SLICE** (FX, 2e appui) : l'onglet FX devient SLICE ; en haut, le motif sur 16 pas (pas ouvert = barre
    pleine violet principal avec halo, pas fermé = petit carré `#2F0E47`) ; MODE, PAT, RATE, DEPTH ; `7/8`.

---

## 4. Notes techniques (écran du FM-1)

- **RGB565** : 5 bits rouge, 6 vert, 5 bleu. Chaque couleur est arrondie (colonne « Rendu réel »).
  Conversion : macro `FA_RGB(r, g, b)` de FMini.
- **Fond** : `#080104` tombe entre deux valeurs. `0x0800` (`#080000`) est un noir un peu rouge ;
  **`0x0801`** (`#080008`) garde la teinte violette : choix proposé.
- **Pas de transparence** : toute couleur « à X % » est précalculée, mélangée au fond (le blanc à
  75 % = `#C1C0C0`, les violets secondaires sombre et moyen…). Sur un autre fond, la recalculer.
- **Glow** : il s'imite par quelques pixels autour de l'élément, en dégradé du violet lumineux vers
  le fond (fonction de mélange `fa_mix` de FMini, ou une table précalculée).
- **Dessin par bandes** : `gfx.c` dessine dans une petite bande hors écran, puis l'envoie à l'écran
  par DMA. Il n'y a pas d'image complète en mémoire.
- **Polices** : générées à la compilation (`tools/gen_aa_font.py`), aujourd'hui lissées 4 bits.
  Tiny5 : sans lissage, tailles natives (§ 2).
