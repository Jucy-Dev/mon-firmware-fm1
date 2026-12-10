#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Prototype FM2 sur le Mac : génère les tables, compile proto/fm2_wav.c, écrit build/proto/fm2/*.wav.
# Ne demande que python3 et le compilateur du Mac (Command Line Tools) : ni Docker, ni toolchain JieLi.
#   proto/fm2_run.sh          puis écouter build/proto/fm2/fm2_tous.wav
set -eu
cd "$(dirname "$0")/.."
OUT=build/proto
mkdir -p "$OUT/fm2"
python3 firmware/engines/tools/gen_engine_tables.py "$OUT/fe_tables.h"
# -fsanitize : le programme s'arrête net sur un débordement d'entier signé ou un accès mémoire hors tableau,
# les erreurs qui sur le FM-1 donneraient du bruit ou un plantage sans message.
cc -std=c99 -O2 -Wall -Wextra -Wshadow -fsanitize=undefined,address -fno-sanitize-recover=all \
   -I "$OUT" -o "$OUT/fm2_wav" proto/fm2_wav.c
"$OUT/fm2_wav" "$OUT/fm2"
