<div align="center">

<img src="docs/interface/img/demarrage.gif" width="240" alt="L'écran de démarrage : TOXIC, by Psychollapse">

# TOXIC

**34 machines à sons pour le synthétiseur M-VAVE FM-1**

[![Licence : GPL-3.0-only](https://img.shields.io/badge/licence-GPL--3.0--only-8A2BE2.svg)](LICENSE)

### 🔊 [Écouter les 34 algos](https://jucy-dev.github.io/mon-firmware-fm1/) &nbsp;·&nbsp; ⬇️ [Installer la version 1.4](https://jucy-dev.github.io/mon-firmware-fm1/webapp/installer/)

[Le projet](#1-le-projet) · [Ce qu'il y a dedans](#2-ce-quil-y-a-dedans) · [Les sonorités](#3-les-sonorités) · [Les écrans](#4-les-écrans) · [L'installer](#5-linstaller)

</div>

---

## 1. Le projet

TOXIC est un firmware libre qui remplace celui du **FM-1**, un petit synthétiseur de poche. Il est fait pour jouer de la **tekno mentale** en live, à
côté d'une boîte à rythmes : bruits aigus et stridents, métal, nappes instables, sons qui passent de gauche à droite.

L'idée tient en un geste : on tourne le potard **ALGORITHM**, et le FM-1 devient une autre machine. L'écran montre comment elle fabrique son son.

<img src="docs/interface/img/accueils.png" width="1000" alt="Huit écrans d'accueil : ACID, FM, LOGIC, TERRAIN, KARPLUS, LORENZ, SPIRALE et POKEY, chacun avec son animation et son explication">

## 2. Ce qu'il y a dedans

Un **algo** est une façon de fabriquer du son. Il y en a **34**, qu'on joue au clavier, avec l'arpégiateur ou avec la boucle.

Avec eux : **315 presets**, un séquenceur de 64 pas qui suit une horloge interne, USB ou MIDI TRS, un arpégiateur, un LFO et des effets.

### Le trajet du son

Tous les algos traversent la même chaîne, dans cet ordre. Un étage à zéro laisse passer le son intact.

<p><img src="docs/img/chaine-du-son.svg" width="800" alt="Clavier ou boucle, puis ALGO, MIX, FILTRE, DRIVE, RING, ROUGH, VOLUME, EFFETS, et la sortie"></p>

Quelques algos y ajoutent leur propre circuit : [ils sont dessinés ici](docs/moteur.md#3-les-algos-au-circuit-particulier).

## 3. Les sonorités

### 🔊 [Ouvrir la page d'écoute](https://jucy-dev.github.io/mon-firmware-fm1/)

Un extrait par algo, avec son explication, son année et son auteur. Chaque nom ci-dessous ouvre directement le bon extrait.

| Famille | Ce qu'on entend | Écouter |
|---|---|---|
| **Leads** | l'acid qui couine, un lead qui déchire, des balayages résonants, un orgue de console, une voix nasale | [ACID](https://jucy-dev.github.io/mon-firmware-fm1/#acid) · [SYNC](https://jucy-dev.github.io/mon-firmware-fm1/#sync) · [VPS](https://jucy-dev.github.io/mon-firmware-fm1/#vps) · [DSF](https://jucy-dev.github.io/mon-firmware-fm1/#dsf) · [MODFM](https://jucy-dev.github.io/mon-firmware-fm1/#modfm) · [FOLD](https://jucy-dev.github.io/mon-firmware-fm1/#fold) · [FBAM](https://jucy-dev.github.io/mon-firmware-fm1/#fbam) · [WALSH](https://jucy-dev.github.io/mon-firmware-fm1/#walsh) · [BITMASK](https://jucy-dev.github.io/mon-firmware-fm1/#bitmask) · [VOSIM](https://jucy-dev.github.io/mon-firmware-fm1/#vosim) |
| **Nappes** | des drones lents, un accord sous une seule touche, du vent habité, une montée sans fin | [ADDITIF](https://jucy-dev.github.io/mon-firmware-fm1/#additif) · [TERRAIN](https://jucy-dev.github.io/mon-firmware-fm1/#terrain) · [SUBHARM](https://jucy-dev.github.io/mon-firmware-fm1/#subharm) · [LORENZ](https://jucy-dev.github.io/mon-firmware-fm1/#lorenz) · [LENIA](https://jucy-dev.github.io/mon-firmware-fm1/#lenia) · [CROISEE](https://jucy-dev.github.io/mon-firmware-fm1/#croisee) · [SPIRALE](https://jucy-dev.github.io/mon-firmware-fm1/#spirale) |
| **Métal** | cloches FM, bols, cordes, ressort, peaux, cymbales et maracas | [FM](https://jucy-dev.github.io/mon-firmware-fm1/#fm) · [BANDES](https://jucy-dev.github.io/mon-firmware-fm1/#bandes) · [KARPLUS](https://jucy-dev.github.io/mon-firmware-fm1/#karplus) · [RESSORT](https://jucy-dev.github.io/mon-firmware-fm1/#ressort) · [MESH](https://jucy-dev.github.io/mon-firmware-fm1/#mesh) · [HEXA](https://jucy-dev.github.io/mon-firmware-fm1/#hexa) · [PHISEM](https://jucy-dev.github.io/mon-firmware-fm1/#phisem) |
| **Bruitages et FX** | moteurs, bips, calculs qui déraillent, larsen strident, insecte, oiseau, vent | [LOGIC](https://jucy-dev.github.io/mon-firmware-fm1/#logic) · [POKEY](https://jucy-dev.github.io/mon-firmware-fm1/#pokey) · [BYTEBEAT](https://jucy-dev.github.io/mon-firmware-fm1/#bytebeat) · [RUNGLER](https://jucy-dev.github.io/mon-firmware-fm1/#rungler) · [PULSAR](https://jucy-dev.github.io/mon-firmware-fm1/#pulsar) · [FEEDFM](https://jucy-dev.github.io/mon-firmware-fm1/#feedfm) · [LARSEN](https://jucy-dev.github.io/mon-firmware-fm1/#larsen) · [GENDYN](https://jucy-dev.github.io/mon-firmware-fm1/#gendyn) · [SYRINX](https://jucy-dev.github.io/mon-firmware-fm1/#syrinx) · [NOISE](https://jucy-dev.github.io/mon-firmware-fm1/#noise) |

## 4. Les écrans

Tout part de l'**accueil**, et **HOME** y ramène toujours. Chaque autre bouton ouvre une page ; un 2e appui ouvre sa voisine.

### L'accueil : choisir

<table>
<tr>
<td width="260"><img src="docs/interface/img/00-accueil.png" width="240" alt="Accueil de l'algo LOGIC"></td>
<td>

**Bouton HOME**

- **ALGORITHM** change d'algo, **PRESETS** change de preset.
- Au milieu, une animation propre à l'algo, qui bouge avec les notes, puis son explication.
- En bas, le preset en cours.

</td>
</tr>
</table>

### Le son : le transformer

Quatre réglages par page, un par potard : **KNOB 1 à 4**. Clique sur le nom d'un écran pour lire ce que fait chacun de ses réglages.

<table>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/05-algo.png" width="190" alt="Écran ALGO"><br><b><a href="docs/comment-ca-marche.md#algo--la-matière">ALGO</a></b><br>bouton <b>SEL</b><br><sub>les réglages propres à l'algo</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/06-mod.png" width="190" alt="Écran MOD"><br><b><a href="docs/comment-ca-marche.md#mod--la-note-qui-bouge">MOD</a></b><br>bouton <b>SEL</b>, 2e appui<br><sub>la hauteur qui bouge</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/07-mix.png" width="190" alt="Écran MIX"><br><b><a href="docs/comment-ca-marche.md#mix--les-couches">MIX</a></b><br>bouton <b>EDIT</b><br><sub>le mélange des couches</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/08-filt.png" width="190" alt="Écran FILT"><br><b><a href="docs/comment-ca-marche.md#filt--louverture">FILT</a></b><br>bouton <b>EDIT</b>, 2e appui<br><sub>le filtre</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/09-env.png" width="190" alt="Écran ENV"><br><b><a href="docs/comment-ca-marche.md#env--la-durée">ENV</a></b><br>bouton <b>ENV</b><br><sub>la forme du volume</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/10-lfo.png" width="190" alt="Écran LFO"><br><b><a href="docs/comment-ca-marche.md#lfo--le-mouvement-lent">LFO</a></b><br>bouton <b>LFO</b><br><sub>un mouvement lent</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/11-fx.png" width="190" alt="Écran FX"><br><b><a href="docs/comment-ca-marche.md#fx--lespace-et-la-saleté">FX</a></b><br>bouton <b>FX</b><br><sub>saturation, écho, réverbération</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/12-slice.png" width="190" alt="Écran SLICE"><br><b><a href="docs/comment-ca-marche.md#slice--le-découpage">SLICE</a></b><br>bouton <b>FX</b>, 2e appui<br><sub>le son découpé en rythme</sub></td>
</tr>
</table>

**GLO** ouvre une dernière page, [PRST](docs/comment-ca-marche.md#prst--le-preset) : le volume, le nombre de voix et la largeur stéréo du preset.

### Le jeu : faire tourner

<table>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/14-arp.png" width="190" alt="Écran ARP"><br><b><a href="docs/comment-ca-marche.md#arp--larpégiateur">ARP</a></b><br>bouton <b>ARP</b><br><sub>l'arpégiateur</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/16-step.png" width="190" alt="Écran STEP"><br><b><a href="docs/comment-ca-marche.md#step-et-seq--la-boucle">STEP</a></b><br>bouton <b>SEQ</b><br><sub>les notes de la boucle</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/18-seq.png" width="190" alt="Écran SEQ"><br><b><a href="docs/comment-ca-marche.md#step-et-seq--la-boucle">SEQ</a></b><br>bouton <b>SEQ</b>, 2e appui<br><sub>tempo, longueur, horloge</sub></td>
</tr>
</table>

**PLAY/STOP** lance ou arrête, **REC** enregistre ce qu'on joue au clavier. Ils marchent depuis n'importe quelle page.

Tous les réglages et les gestes : [L'interface](docs/interface/README.md).

## 5. L'installer

**Version 1.4.** Il faut un FM-1, un câble USB qui transporte les données, et Chrome ou Edge sur un ordinateur.

1. Branche le FM-1 directement sur l'ordinateur et allume-le.
2. Ouvre l'[installeur](https://jucy-dev.github.io/mon-firmware-fm1/webapp/installer/), clique sur **Vérifier** et autorise l'accès MIDI : la page doit dire « FM-1 trouvé ».
3. Clique sur **Installer** et laisse le câble branché jusqu'à « Terminé ».
4. Le FM-1 redémarre sur **TOXIC**. Maintiens **HOME** : la version s'affiche.

**Lancer l'installeur depuis son ordinateur** (il faut Python 3) :

```sh
git clone https://github.com/Jucy-Dev/mon-firmware-fm1.git
cd mon-firmware-fm1
python3 -m http.server 8010 -d docs
```

Puis ouvre <http://localhost:8010/webapp/installer/> dans Chrome ou Edge. Ouvrir le fichier HTML directement ne marche pas : le navigateur bloque le
chargement du firmware. **Ctrl + C** arrête le serveur.

**Sans navigateur**, en ligne de commande :

```sh
pip3 install mido python-rtmidi
python3 tools/fm1_install.py docs/firmware/toxic-1.4.fwsc
```

Maintenir **HOME** affiche la version installée. TOXIC ne reprend ni les sons ni les boucles d'un autre firmware : sauvegarde d'abord ce que tu veux
garder.

**Revenir au firmware officiel** : dans l'installeur, ouvre « Revenir au firmware officiel » et choisis le fichier `FM-1.fwsc` (V15 ou V16)
téléchargé chez [M-VAVE](https://www.m-vave.com/download).

C'est un firmware non officiel, sans garantie : tu l'installes à tes risques. Si une installation échoue et que le FM-1 ne démarre plus, il faut un
[FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter) pour le réparer.

Pour compiler soi-même : [BUILDING.md](BUILDING.md).

## Pour aller plus loin

| | |
|---|---|
| [**Comment ça marche**](docs/comment-ca-marche.md) | chaque écran expliqué : ce qu'il montre, ce que chaque réglage fait au son |
| [**Les 34 algos**](docs/algos.md) | l'histoire de chacun, ses potards, un extrait à télécharger |
| [**Le moteur**](docs/moteur.md) | la chaîne du son, étage par étage |
| [**L'interface**](docs/interface/README.md) | tous les boutons, gestes et écrans |

## Crédits et licence

Ce firmware est un fork de [**Felucca**](https://github.com/hugelton/Felucca) de **Leo Kuroshita** (Hügelton Instruments), qui fournit le bas niveau, le
séquenceur et les effets. Il utilise aussi [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) et
[felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0). Felucca n'assure pas le support de ce fork.

Logiciel libre sous [GPL-3.0-only](LICENSE). Détails : [CREDITS.md](CREDITS.md) et [LICENSING.md](LICENSING.md).

M-VAVE et FM-1 sont des marques de leurs propriétaires. Ce projet n'est ni affilié à M-VAVE, ni approuvé par M-VAVE.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments, pour Felucca. Copyright (C) 2026 Julien Salies, pour les algos et le moteur.
