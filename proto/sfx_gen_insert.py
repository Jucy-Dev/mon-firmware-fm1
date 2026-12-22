#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""Recopie les presets générés (build/proto/gen/presets.txt, écrit par proto/sfx_gen.sh) dans
firmware/src/eng_sfx.c, entre les repères « générés : début / fin » de SFX_PRESETS[] et de SFX_PATCHES[].
Ce qui est entre les repères est remplacé ; les presets validés (avant les repères) ne bougent pas.

    proto/sfx_gen.sh && python3 proto/sfx_gen_insert.py
"""
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SRC = os.path.join(ROOT, "firmware/src/eng_sfx.c")
GEN = os.path.join(ROOT, "build/proto/gen/presets.txt")
BEGIN = "    /* ---- presets générés (proto/sfx_gen.c) : début ---- */\n"
END = "    /* ---- presets générés : fin ---- */\n"


def main():
    gen = open(GEN, encoding="utf-8").read()
    presets, patches = gen.split("/* ---- SFX_PATCHES ---- */\n")
    presets = presets.replace("/* ---- SFX_PRESETS ---- */\n", "")
    src = open(SRC, encoding="utf-8").read()
    if "triés à l'écoute" in src:                      # la banque générée a été triée : ne pas l'écraser
        sys.exit("eng_sfx.c contient des presets générés déjà triés à l'écoute : rien n'est recopié "
                 "(retirer ce bloc à la main d'abord, si c'est vraiment voulu)")
    for table, body in (("SFX_PRESETS", presets), ("SFX_PATCHES", patches)):
        start = src.index("static const %s SFX_%s[] = {" % ("preset_t" if table == "SFX_PRESETS" else "sfx_patch_t",
                                                              table[4:]))
        close = src.index("\n};\n", start) + 1          # la ligne « }; » qui ferme le tableau
        part = src[start:close]
        if BEGIN in part:
            a = start + part.index(BEGIN)
            b = start + part.index(END) + len(END)
            src = src[:a] + BEGIN + body + END + src[b:]
        else:
            src = src[:close] + BEGIN + body + END + src[close:]
    open(SRC, "w", encoding="utf-8").write(src)
    n = len(re.findall(r'^\s+\{"', presets, re.M))
    print("-> %d presets générés recopiés dans %s" % (n, os.path.relpath(SRC, ROOT)))


if __name__ == "__main__":
    sys.exit(main())
