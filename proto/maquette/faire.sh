#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# La maquette jouable -> build/proto/maquette/maquette.html, et une page d'écoute, un son et une fiche par algo -> ecoute.html (à ouvrir dans un navigateur).
# Demande seulement python3 et le compilateur du Mac (Command Line Tools) : ni Docker, ni toolchain JieLi.
#   proto/maquette/faire.sh          refait la page
#   proto/maquette/faire.sh essais   essaie d'abord, sous sanitizers et en parallèle, chaque preset (et égalise les niveaux) puis des
#                                    réglages au hasard. À lancer après un changement du moteur, d'un algo ou d'un preset.
#   proto/maquette/faire.sh cout     instructions par échantillon de chaque algo, et mémoire
set -eu
cd "$(dirname "$0")/../.."
O=build/proto/maquette
mkdir -p "$O"
python3 firmware/engines/tools/gen_engine_tables.py "$O/fe_tables.h"
python3 tools/gen_alg_tables.py "$O/alg_tables.h"
cmp -s "$O/alg_tables.h" firmware/src/algos/alg_tables.h || { echo "alg_tables.h n'est plus à jour : python3 tools/gen_alg_tables.py firmware/src/algos/alg_tables.h"; exit 1; }
W="-std=c99 -Wall -Wextra -Wshadow -Wno-unused-function -Wno-unused-const-variable -I $O"
if [ "${1:-}" = essais ]; then
    rm -f "$O/gains.json"
    python3 proto/maquette/liste.py "$O/presets.h"
    cc $W -g -O1 -fsanitize=undefined,address -fno-sanitize-recover=all -o "$O/essai_san" proto/maquette/essai.c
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
if [ "${1:-}" = cout ]; then                         # sans SIMD : le pi32v2 n'en a pas
    cc $W -O2 -fno-vectorize -fno-slp-vectorize -o "$O/essai_cout" proto/maquette/essai.c
    "$O/essai_cout" cout
fi
cc --target=wasm32 -nostdlib -ffreestanding -fvisibility=default $W -O2 -c -o "$O/web.o" proto/maquette/web.c
python3 proto/maquette/page.py page "$O"
