#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# La maquette jouable -> build/proto/maquette/maquette.html, et une page d'écoute, un son et une fiche par algo -> ecoute.html (à ouvrir dans un navigateur).
# Demande seulement python3 et le compilateur du Mac (Command Line Tools) : ni Docker, ni toolchain JieLi.
# Si ce compilateur ne connaît pas wasm32 : brew install llvm, puis WASM_CC=/opt/homebrew/opt/llvm/bin/clang proto/maquette/faire.sh
#   proto/maquette/faire.sh          refait la page
#   proto/maquette/faire.sh essais   essaie d'abord, sous sanitizers et en parallèle, chaque preset (et égalise les niveaux) puis des
#                                    réglages au hasard. À lancer après un changement du moteur, d'un algo ou d'un preset.
#   proto/maquette/faire.sh site     refait seulement ce que montre GitHub : docs/sons/ et docs/index.html (demande ffmpeg)
#   proto/maquette/faire.sh nouveaux les 7 timbres à l'écoute (ALG_ESSAIS) : essais, coût, puis build/proto/nouveaux/nouveaux.html
#   proto/maquette/faire.sh cout     instructions par échantillon de chaque algo, et mémoire
# Si le programme se bloque au démarrage (AddressSanitizer sur macOS 26.5) : SAN=undefined devant la commande.
set -eu
cd "$(dirname "$0")/../.."
O=build/proto/maquette
MODE="${1:-}"
E=""
if [ "$MODE" = nouveaux ]; then
    O=build/proto/nouveaux
    E="-DALG_ESSAIS"
    export ALG_ESSAIS=1
fi
mkdir -p "$O"
python3 firmware/engines/tools/gen_engine_tables.py "$O/fe_tables.h"
python3 tools/gen_alg_tables.py "$O/alg_tables.h"
cmp -s "$O/alg_tables.h" firmware/src/algos/alg_tables.h || { echo "alg_tables.h n'est plus à jour : python3 tools/gen_alg_tables.py firmware/src/algos/alg_tables.h"; exit 1; }
W="-std=c99 -Wall -Wextra -Wshadow -Wno-unused-function -Wno-unused-const-variable -I $O $E"
if [ "$MODE" = essais ] || [ "$MODE" = nouveaux ]; then
    rm -f "$O/gains.json"
    python3 proto/maquette/liste.py "$O/presets.h"
    cc $W -g -O1 -fsanitize="${SAN:-undefined,address}" -fno-sanitize-recover=all -o "$O/essai_san" proto/maquette/essai.c
    PIDS=""
    for p in 0 1 2 3 4 5; do "$O/essai_san" presets $p 6 > "$O/niveaux$p.jsonl" & PIDS="$PIDS $!"; done
    for p in $PIDS; do wait "$p"; done               # une part en échec arrête tout
    PIDS=""
    for p in 0 1 2 3 4 5; do "$O/essai_san" hasard $p 6 & PIDS="$PIDS $!"; done
    for p in $PIDS; do wait "$p"; done
    cat "$O"/niveaux?.jsonl > "$O/niveaux.jsonl"
    python3 proto/maquette/page.py gains "$O/niveaux.jsonl" "$O/gains.json"
fi
python3 proto/maquette/liste.py "$O/presets.h" "$O/gains.json"
if [ "${1:-}" = site ]; then
    python3 proto/maquette/sons.py "$O"
    exit 0
fi
if [ "$MODE" = cout ] || [ "$MODE" = nouveaux ]; then                         # sans SIMD : le pi32v2 n'en a pas
    cc $W -O2 -fno-vectorize -fno-slp-vectorize -o "$O/essai_cout" proto/maquette/essai.c
    "$O/essai_cout" cout
fi
"${WASM_CC:-cc}" --target=wasm32 -nostdlib -ffreestanding -fvisibility=default $W -O2 -c -o "$O/web.o" proto/maquette/web.c
python3 proto/maquette/page.py page "$O"
