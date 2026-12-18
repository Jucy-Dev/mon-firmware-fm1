# Charte graphique de l'interface SFX

Couleurs imposées pour toute l'interface du firmware (écran, écran d'accueil, maquettes HTML,
émulateur). Aucune autre couleur sans accord explicite.

## Couleurs

### Principales (les 3 qui font l'identité)

| Rôle | Hex | RGB565 (écran) | Rendu réel à l'écran |
|---|---|---|---|
| Fond (base) | `#080104` | `0x0801` (voir note) | `#080008` |
| Accent violet | `#CB00F5` | `0xC81E` | `#CE00F7` |
| Violet lumineux (glow) | `#BC13FE` | `0xB89F` | `#BD10FF` |

### Variantes (nuances pour les informations secondaires)

| Rôle | Hex | RGB565 (écran) | Rendu réel à l'écran |
|---|---|---|---|
| Accent des tags et soulignés | `#E040FB` | `0xE21F` | `#E741FF` |
| Texte | `#FFFFFF` | `0xFFFF` | `#FFFFFF` |
| Texte secondaire (blanc à 75 % sur le fond) | `#C1C0C0` | `0xC618` | `#C6C3C6` |
| Spectre de l'accueil, haut | `#6A3BFF` | `0x69DF` | `#6B38FF` |

## Notes techniques (écran du FM-1)

- **L'écran est en RGB565** (16 bits : 5 bits rouge, 6 vert, 5 bleu), pas en 24 bits. Chaque
  couleur est arrondie : la colonne « Rendu réel » montre ce que l'écran affiche vraiment. La
  macro de conversion est celle de FMini (`FA_RGB(r, g, b)` dans `fmini_app.c`).
- **Fond** : `#080104` tombe pile entre deux valeurs. La conversion directe donne `0x0800`
  (`#080000`, un noir légèrement rouge) ; `0x0801` (`#080008`) garde la teinte violette. Choix
  proposé : `0x0801`.
- **Pas de transparence à l'écran** : le « blanc à 75 % » est précalculé, mélangé au fond
  (`0,75 × blanc + 0,25 × fond` = `#C1C0C0`). Sur un autre fond que la base, le recalculer.
- **Glow** : l'écran ne sait pas faire de vrai halo. Il s'imite par quelques pixels autour de
  l'élément, en dégradé du violet lumineux vers le fond (fonction de mélange `fa_mix` de FMini,
  ou une table de dégradé précalculée).
- Écran : 240 × 240 pixels (ST7789V).

## Typographie et maquette de référence

- **Police : Tiny5** (police pixel fine, traits d'un pixel, une seule graisse, licence libre OFL),
  choisie le 2026-12-18. C'est la seule version gardée : les essais Inter Tight et Silkscreen ont
  été retirés de la maquette (ils restent dans l'historique des versions de la maquette).
- **Maquette** : https://claude.ai/artifact/QwyzjcEMejYhMW2vEQ7QrF : accueil + 7 pages
  (OSC, MOD, MIX, FILT, ENV, LFO, FX). Des détails seront ajustés plus tard.
- La police d'Elektron n'est pas libre de droits : on ne peut pas l'utiliser.
- **Accueil** : en haut à gauche, **Psychollapse** en **dégradé vertical**, du bleu-violet du
  spectre `#6A3BFF` (haut des lettres) au rose des tags `#E040FB` (bas), avec un halo violet
  lumineux, comme les barres du spectre. Sur l'écran : une couleur par ligne de pixels, précalculée.
  En dessous : le spectre (environ 40 % de la hauteur), puis le numéro, le tag et le nom du preset.
- **Choix du preset = carrousel vertical sur l'accueil** : tourner le potard PRESETS fait défiler
  les noms de haut en bas. Le preset courant est au centre, en grand et en blanc ; le précédent
  est au-dessus et le suivant en dessous, avec leur numéro, en petit et semi-transparents (45 %),
  fondus vers le haut et le bas. Le numéro et le tag au-dessus suivent le preset courant.
  Glissement d'environ 0,3 s (sur l'écran : quelques images).
- **Pages (8)** : OSC, MOD, MIX, FILT, ENV, LFO, FX, PRST (réglages du preset : VOLUME, MODE
  mono/poly, SPREAD = largeur stéréo des voix, TAG). Le FM-1 n'a pas de bouton PRST.
  **Boutons (validés le 2026-12-18)** : HOME = accueil ; SCL = OSC puis MOD ; EDIT = MIX puis FILT ;
  ENV ; LFO ; FX ; GLO = PRST ; SAVE = enregistrer le preset. SELECT passe aussi d'une page à
  la suivante.
- Dans le firmware, Tiny5 devra être convertie en police bitmap (comme les polices actuelles,
  générées par les outils de `tools/`).
