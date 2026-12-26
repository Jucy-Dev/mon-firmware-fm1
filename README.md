<div align="center">

<img src="docs/interface/img/demarrage.gif" width="240" alt="L'écran de démarrage : TOXIC, by Psychollapse">

# TOXIC

**34 machines à sons pour le synthétiseur M-VAVE FM-1**

[![Licence : GPL-3.0-only](https://img.shields.io/badge/licence-GPL--3.0--only-8A2BE2.svg)](LICENSE)

### 🔊 [Écouter les 34 algos](https://jucy-dev.github.io/mon-firmware-fm1/) &nbsp;·&nbsp; ⬇️ [Installer la version 1.0](https://jucy-dev.github.io/mon-firmware-fm1/webapp/installer/)

[Le projet](#1-le-projet) · [Ce qu'il y a dedans](#2-ce-quil-y-a-dedans) · [Les sonorités](#3-les-sonorités) · [Les écrans](#4-les-écrans) · [L'installer](#5-linstaller)

</div>

---

## 1. Le projet

TOXIC est un firmware libre qui remplace celui du **FM-1**, un petit synthétiseur de poche. Il est fait pour jouer de la **tekno mentale** en live, à
côté d'une boîte à rythmes : bruits aigus et stridents, métal, nappes instables, sons qui passent de gauche à droite.

L'idée tient en un geste : on tourne le potard **ALGORITHM**, et le FM-1 devient une autre machine. L'écran montre comment elle fabrique son son.

<img src="docs/interface/img/accueils.png" width="1000" alt="Huit écrans d'accueil : ACID, FM, LOGIC, TERRAIN, KARPLUS, LENIA, NUEE et CELLULES, chacun avec son animation et son explication">

## 2. Ce qu'il y a dedans

Un **algo** est une façon de fabriquer du son ou des notes. Il y en a 34, de deux sortes :

| | | |
|---|---|---|
| **27 timbres** | fabriquent le son | on les joue au clavier, avec l'arpégiateur ou avec la boucle |
| **7 compositions** | choisissent les notes | elles jouent toutes seules, avec le timbre en cours |

Avec eux : **287 presets**, un séquenceur de 64 pas qui suit une horloge interne, USB ou MIDI TRS, un arpégiateur, un LFO et des effets.

### Le trajet du son

Tous les timbres traversent la même chaîne, dans cet ordre. Un étage à zéro laisse passer le son intact.

<p><img src="docs/img/chaine-du-son.svg" width="800" alt="Clavier ou composition, puis ALGO, MIX, FILTRE, DRIVE, RING, ROUGH, VOLUME, EFFETS, et la sortie"></p>

Quelques algos y ajoutent leur propre circuit : [ils sont dessinés ici](docs/moteur.md#3-les-algos-au-circuit-particulier).

## 3. Les sonorités

### 🔊 [Ouvrir la page d'écoute](https://jucy-dev.github.io/mon-firmware-fm1/)

Un extrait par algo, avec son explication, son année et son auteur. Chaque nom ci-dessous ouvre directement le bon extrait.

**Les timbres**

| Famille | Ce qu'on entend | Écouter |
|---|---|---|
| **Classiques** | l'acid qui couine, les cloches FM, le vent, la vapeur | [ACID](https://jucy-dev.github.io/mon-firmware-fm1/#acid) · [FM](https://jucy-dev.github.io/mon-firmware-fm1/#fm) · [BITMASK](https://jucy-dev.github.io/mon-firmware-fm1/#bitmask) · [NOISE](https://jucy-dev.github.io/mon-firmware-fm1/#noise) |
| **Numériques** | du métal sale, des bips de vieille console, des calculs qui déraillent | [LOGIC](https://jucy-dev.github.io/mon-firmware-fm1/#logic) · [WALSH](https://jucy-dev.github.io/mon-firmware-fm1/#walsh) · [BYTEBEAT](https://jucy-dev.github.io/mon-firmware-fm1/#bytebeat) · [FBAM](https://jucy-dev.github.io/mon-firmware-fm1/#fbam) · [FEEDFM](https://jucy-dev.github.io/mon-firmware-fm1/#feedfm) |
| **Brillants** | des sons clairs et tranchants, des balayages résonants | [MODFM](https://jucy-dev.github.io/mon-firmware-fm1/#modfm) · [DSF](https://jucy-dev.github.io/mon-firmware-fm1/#dsf) · [VPS](https://jucy-dev.github.io/mon-firmware-fm1/#vps) · [FOLD](https://jucy-dev.github.io/mon-firmware-fm1/#fold) · [TERRAIN](https://jucy-dev.github.io/mon-firmware-fm1/#terrain) · [ADDITIF](https://jucy-dev.github.io/mon-firmware-fm1/#additif) |
| **Voix** | un robot nasal, une voix cachée dans du vent ou du feu | [VOSIM](https://jucy-dev.github.io/mon-firmware-fm1/#vosim) · [CROISEE](https://jucy-dev.github.io/mon-firmware-fm1/#croisee) |
| **Chaotiques** | des ondes qui se redessinent, qui se bousculent, des grains | [GENDYN](https://jucy-dev.github.io/mon-firmware-fm1/#gendyn) · [RUNGLER](https://jucy-dev.github.io/mon-firmware-fm1/#rungler) · [PULSAR](https://jucy-dev.github.io/mon-firmware-fm1/#pulsar) |
| **Métal** | barres, bols, cordes, peaux et maracas | [BANDES](https://jucy-dev.github.io/mon-firmware-fm1/#bandes) · [KARPLUS](https://jucy-dev.github.io/mon-firmware-fm1/#karplus) · [MESH](https://jucy-dev.github.io/mon-firmware-fm1/#mesh) · [PHISEM](https://jucy-dev.github.io/mon-firmware-fm1/#phisem) |
| **Nappes** | des drones lents, qui bougent tout seuls | [SUBHARM](https://jucy-dev.github.io/mon-firmware-fm1/#subharm) · [LORENZ](https://jucy-dev.github.io/mon-firmware-fm1/#lorenz) · [LENIA](https://jucy-dev.github.io/mon-firmware-fm1/#lenia) |

**Les compositions**

| Famille | Ce qu'on entend | Écouter |
|---|---|---|
| **Mélodies** | un riff qui se réinvente, une phrase qui pousse, une nuée qui vole de gauche à droite | [MARKOV](https://jucy-dev.github.io/mon-firmware-fm1/#markov) · [PLANTES](https://jucy-dev.github.io/mon-firmware-fm1/#plantes) · [MARCHE](https://jucy-dev.github.io/mon-firmware-fm1/#marche) · [NUEE](https://jucy-dev.github.io/mon-firmware-fm1/#nuee) |
| **Rythmes** | des boucles qui se réécrivent, des cercles décalés, un groove cassé | [CELLULES](https://jucy-dev.github.io/mon-firmware-fm1/#cellules) · [EUCLIDE](https://jucy-dev.github.io/mon-firmware-fm1/#euclide) · [MORSE](https://jucy-dev.github.io/mon-firmware-fm1/#morse) |

## 4. Les écrans

Tout part de l'**accueil**, et **HOME** y ramène toujours. Chaque autre bouton ouvre une page ; un 2e appui ouvre sa voisine.

### L'accueil : choisir

<table>
<tr>
<td width="260"><img src="docs/interface/img/00-accueil.png" width="240" alt="Accueil de l'algo LOGIC"></td>
<td>

**Bouton HOME**

- **ALGORITHM** change d'algo, **PRESETS** change de preset.
- Au milieu, une animation dessinée à partir du son ou des calculs de l'algo, puis son explication.
- En bas, le preset en cours et le suivant.

</td>
</tr>
</table>

### Le son : le transformer

Quatre réglages par page, un par potard : **KNOB 1 à 4**.

<table>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/05-algo.png" width="190" alt="Écran ALGO"><br><b>ALGO</b><br>bouton <b>SEL</b><br><sub>les réglages propres à l'algo</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/06-mod.png" width="190" alt="Écran MOD"><br><b>MOD</b><br>bouton <b>SEL</b>, 2e appui<br><sub>la hauteur qui bouge</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/07-mix.png" width="190" alt="Écran MIX"><br><b>MIX</b><br>bouton <b>EDIT</b><br><sub>le mélange des couches</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/08-filt.png" width="190" alt="Écran FILT"><br><b>FILT</b><br>bouton <b>EDIT</b>, 2e appui<br><sub>le filtre</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/09-env.png" width="190" alt="Écran ENV"><br><b>ENV</b><br>bouton <b>ENV</b><br><sub>la forme du volume</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/10-lfo.png" width="190" alt="Écran LFO"><br><b>LFO</b><br>bouton <b>LFO</b><br><sub>un mouvement lent</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/11-fx.png" width="190" alt="Écran FX"><br><b>FX</b><br>bouton <b>FX</b><br><sub>saturation, écho, réverbération</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/12-slice.png" width="190" alt="Écran SLICE"><br><b>SLICE</b><br>bouton <b>FX</b>, 2e appui<br><sub>le son découpé en rythme</sub></td>
</tr>
</table>

**GLO** ouvre une dernière page, PRST : le volume, le nombre de voix et la largeur stéréo du preset.

### Le jeu : faire tourner

<table>
<tr>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/14-arp.png" width="190" alt="Écran ARP"><br><b>ARP</b><br>bouton <b>ARP</b><br><sub>l'arpégiateur</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/15-compo.png" width="190" alt="Écran COMPO"><br><b>COMPO</b><br>bouton <b>ARP</b>, 2e appui<br><sub>la composition qui joue</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/16-step.png" width="190" alt="Écran STEP"><br><b>STEP</b><br>bouton <b>SEQ</b><br><sub>les notes de la boucle</sub></td>
<td align="center" valign="top" width="25%"><img src="docs/interface/img/18-seq.png" width="190" alt="Écran SEQ"><br><b>SEQ</b><br>bouton <b>SEQ</b>, 2e appui<br><sub>tempo, longueur, horloge</sub></td>
</tr>
</table>

**PLAY/STOP** lance ou arrête, **REC** enregistre ce qu'on joue au clavier. Ils marchent depuis n'importe quelle page.

Tous les réglages et les gestes : [L'interface](docs/interface/README.md).

## 5. L'installer

**Version 1.0.** Il faut un FM-1, un câble USB qui transporte les données, et Chrome ou Edge sur un ordinateur.

1. Branche le FM-1 directement sur l'ordinateur et allume-le.
2. Ouvre l'[installeur](https://jucy-dev.github.io/mon-firmware-fm1/webapp/installer/), appuie sur **Installer** et autorise l'accès MIDI.
3. Laisse le câble branché jusqu'à « Terminé ». Le FM-1 redémarre sur **TOXIC**.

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
python3 tools/fm1_install.py docs/firmware/toxic-1.0.fwsc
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
| [**Comment ça marche**](docs/comment-ca-marche.md) | ce que chaque réglage fait au son |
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
