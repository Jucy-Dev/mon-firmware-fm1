# Felucca

[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)

> Felucca is not actively maintained. I'm now developing [Fune](https://github.com/hugelton/Fune).

Felucca is open-source custom synthesizer firmware for the **M-VAVE FM-1**.

The FM-1 is the only supported hardware target. This project does not provide, maintain, or accept requests for ports to other devices or software platforms.

## Ce fork : 34 algos pour la tekno

Fork personnel de Felucca, en cours de développement : un firmware pour l'ambiance de mes lives, qui met **34 algos** dans le FM-1. 27 fabriquent
un timbre (Xenakis, bytebeat, Lorenz, Trautonium, vocodeur...), 7 composent (Markov, L-systèmes, nuées, rythmes euclidiens...). On les choisit avec
le potard ALGORITHM, et l'accueil explique celui qui joue. Le moteur et les algos sont écrits et réglés à l'écoute ; ils ne sont **pas encore
branchés dans le firmware**.

<img src="docs/interface/img/machine.png" width="680" alt="La maquette jouable du firmware">

- [Les algos : liste, compositions, presets](docs/algos.md)
- [Le moteur : la chaîne du son et ses réglages](docs/moteur.md)
- [L'interface : boutons et pages, avec les captures d'écran](docs/interface/README.md)
- [Charte graphique](docs/charte-graphique.md)
- [Journal des sessions](JOURNAL.md)

**L'essayer sur un Mac**, sans FM-1 : `proto/maquette/faire.sh`, puis ouvrir `build/proto/maquette/maquette.html`.

Le reste de ce README est celui de Felucca, d'origine.

## Install

**Stable release: 1.8.4.** Connect your FM-1 by USB and use the [web installer](https://hugelton.github.io/Felucca/) in Chrome or Edge. The installer offers a way back to the official V15 or V16 firmware. Back up your projects and presets before changing firmware.

**Newer FM-1 flash.** Some newer FM-1 units use UC25HQ80 flash (JEDEC ID `0xB36014`). 1.8.2 and later recognise it. On such a unit, 1.8.1 and earlier cannot start an update; see the [1.8.2 release notes](https://github.com/hugelton/Felucca/releases/tag/v1.8.2) for the way back through the official V15.

## Project resources

- [Web installer](https://hugelton.github.io/Felucca/)
- [Web editor](https://hugelton.github.io/Felucca/webapp/editor/) ([source](https://github.com/hugelton/Felucca-WebApp))
- [Try it in your browser](https://hugelton.github.io/Felucca/webapp/try/): a demo of the firmware, no FM-1 needed
- [Manual and release notes](https://github.com/hugelton/Felucca/wiki/Home)
- [Building from source](BUILDING.md)
- [Issue tracker](https://github.com/hugelton/Felucca/issues)

The firmware uses [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) for its built-in sound engines and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0) for the FM-1 hardware layer. Neither repository implies support for Felucca on other hardware.

## Development and support

Felucca focuses on the FM-1. Third-party modifications and ports are independent projects and are not tested or supported here. Contributions are considered at the maintainer's discretion; no development schedule or ongoing support is promised.

Earlier ports to other platforms (a desktop with SDL2, a libretro core, PortMaster, the M5Stack CoreS3) are kept for research on the [research/platforms](https://github.com/hugelton/Felucca/tree/research/platforms) branch. They come with no guarantee or support; fork the repository to use them.

Felucca is developed with the assistance of AI coding agents (code, tests, documentation, translation, maintenance). Design, features, sounds and direction are the maintainer's or the community's; no generative AI is used for music, icons or artwork. See [On AI-Assisted Development and Responsibility](https://github.com/hugelton/Felucca/discussions/166).

## Credits and licence

Felucca is free software under [GPL-3.0-only](LICENSE); the Hügelton Sample Pack is CC0 1.0. The engines and hardware layer retain their own licences. See [CREDITS.md](CREDITS.md) and [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 are trademarks of their respective owners. Felucca is not affiliated with, endorsed by or supported by M-VAVE.

Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
