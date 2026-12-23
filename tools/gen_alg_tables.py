#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""Écrit les tables des algos (firmware/src/algos/) : exponentielle et lorentzienne, en Q15."""
import math
import sys


def table(name, vals, note):
    rows = [", ".join(str(v) for v in vals[i:i + 16]) for i in range(0, len(vals), 16)]
    return f"/* {note} */\nstatic const int16_t {name}[{len(vals)}] = {{\n    " + ",\n    ".join(rows) + "\n};\n"


def main():
    out = "/* SPDX-License-Identifier: GPL-3.0-only */\n/* écrit par tools/gen_alg_tables.py : ne pas modifier */\n#include <stdint.h>\n"
    out += table("ALG_EXP", [round(32767 * math.exp(-8 * i / 256)) for i in range(257)], "exp(-x), x = i / 32 (0 .. 8), Q15")
    out += table("ALG_LOR", [round(32767 / (1 + (i / 16) ** 2)) for i in range(513)], "1 / (1 + x^2), x = i / 16 (0 .. 32), Q15")
    # LENIA : l'anneau de voisins (rayon 4), poids gaussien autour de la moitié du rayon, somme = 4096
    ring = [(x, y, math.exp(-((math.hypot(x, y) / 4 - 0.5) / 0.15) ** 2 / 2)) for y in range(-4, 5) for x in range(-4, 5)
            if 0 < math.hypot(x, y) <= 4]
    tot = sum(w for _, _, w in ring)
    ring = [(x, y, round(4096 * w / tot)) for x, y, w in ring]
    ring = [r for r in ring if r[2]]
    out += "static const int16_t ALG_RING[%d][3] = {%s};\n" % (len(ring), ", ".join("{%d, %d, %d}" % r for r in ring))
    with open(sys.argv[1], "w", encoding="utf-8") as f:
        f.write(out)


if __name__ == "__main__":
    main()
