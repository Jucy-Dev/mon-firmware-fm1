#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Prototype SFX sur le Mac : génère les tables, compile proto/sfx_wav.c, écrit build/proto/sfx/*.wav.
# Ne demande que python3 et le compilateur du Mac (Command Line Tools) : ni Docker, ni toolchain JieLi.
#   proto/sfx_run.sh          puis écouter build/proto/sfx/sfx_tous.wav
set -eu
cd "$(dirname "$0")/.."
OUT=build/proto
mkdir -p "$OUT/sfx"
python3 firmware/engines/tools/gen_engine_tables.py "$OUT/fe_tables.h"
# -fsanitize : le programme s'arrête net sur un débordement d'entier signé ou un accès mémoire hors tableau,
# les erreurs qui sur le FM-1 donneraient du bruit ou un plantage sans message.
# Si le programme se bloque au démarrage (AddressSanitizer sur macOS 26.5) : SAN=undefined devant la commande.
cc -std=c99 -O2 -Wall -Wextra -Wshadow -fsanitize="${SAN:-undefined,address}" -fno-sanitize-recover=all \
   -I "$OUT" -o "$OUT/sfx_wav" proto/sfx_wav.c
"$OUT/sfx_wav" "$OUT/sfx"
