#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Générateur de presets TOXIC (voir proto/sfx_gen.c) : écrit build/proto/gen/presets.txt et build/proto/gen/*.wav.
# Sans sanitizers (le générateur rend des milliers de candidats) ; proto/sfx_run.sh les vérifie ensuite, avec.
set -eu
cd "$(dirname "$0")/.."
OUT=build/proto
mkdir -p "$OUT/gen"
rm -f "$OUT"/gen/gen_*.wav
python3 firmware/engines/tools/gen_engine_tables.py "$OUT/fe_tables.h"
cc -std=c99 -O2 -Wall -Wextra -Wno-unused-function -I "$OUT" -o "$OUT/sfx_gen" proto/sfx_gen.c -lm
"$OUT/sfx_gen" "$OUT/gen"
