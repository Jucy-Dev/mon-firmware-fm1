#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""Assemble la maquette jouable (appelé par faire.sh).

    page.py gains niveaux.jsonl gains.json   un gain (Q8) par preset : tous au même niveau RMS
    page.py page  DOSSIER                    DOSSIER/web.o + maquette.html + liste.py + tiny5.json -> DOSSIER/maquette.html, un seul fichier
"""
import base64
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import fiches  # noqa: E402
import liste  # noqa: E402

TARGET_RMS = 5500


# ------------------------------------------------------------------ WebAssembly : du .o au module
# Un .o d'UNE seule unité contient déjà les bonnes adresses provisoires (LLVM les écrit dans l'ordre des segments,
# à partir de 0) : il manque seulement la section des exports, dont les noms sont dans la section « linking ».
# Format : https://github.com/WebAssembly/tool-conventions/blob/main/Linking.md
def leb(b, i):
    r = s = 0
    while True:
        c = b[i]
        i += 1
        r |= (c & 127) << s
        s += 7
        if c < 128:
            return r, i


def uleb(n):
    out = bytearray()
    while True:
        c = n & 127
        n >>= 7
        out.append(c | (128 if n else 0))
        if not n:
            return bytes(out)


def link(obj):
    assert obj[:8] == b"\0asm\1\0\0\0"
    i, secs, exports, data_end = 8, [], [], 0
    while i < len(obj):
        sid = obj[i]
        size, i = leb(obj, i + 1)
        body = obj[i:i + size]
        i += size
        if sid != 0:
            secs.append((sid, body))
            continue
        n, j = leb(body, 0)
        if body[j:j + n] != b"linking":
            continue
        j += n
        _, j = leb(body, j)                      # version
        while j < len(body):
            kind = body[j]
            sz, j = leb(body, j + 1)
            end = j + sz
            if kind == 8:                        # table des symboles
                cnt, j = leb(body, j)
                for _ in range(cnt):
                    k = body[j]
                    flags, j = leb(body, j + 1)
                    if k in (0, 2, 4, 5):        # fonction, global, événement, table
                        idx, j = leb(body, j)
                        if not flags & 0x10 or flags & 0x40:
                            ln, j = leb(body, j)
                            name = body[j:j + ln].decode()
                            j += ln
                            if k == 0 and name.startswith("w_"):
                                exports.append((name, idx))
                    elif k == 1:                 # donnée
                        ln, j = leb(body, j)
                        j += ln
                        if not flags & 0x10:
                            for _ in range(3):
                                _, j = leb(body, j)
                    else:                        # section
                        _, j = leb(body, j)
            j = end
    for sid, body in secs:
        if sid == 11:                            # fin des données : la pile se met après
            cnt, j = leb(body, 0)
            for _ in range(cnt):
                mode, j = leb(body, j)
                assert mode == 0 and body[j] == 0x41
                off, j = leb(body, j + 1)        # i32.const (positif, donc lisible comme un entier sans signe)
                assert body[j] == 0x0B
                n, j = leb(body, j + 1)
                data_end = max(data_end, off + n)
                j += n
    exp = uleb(len(exports)) + b"".join(uleb(len(n)) + n.encode() + b"\0" + uleb(k) for n, k in exports)
    out, done = bytearray(obj[:8]), False
    for sid, body in secs:
        if not done and (sid in (8, 9, 10, 11, 12)):
            out += b"\7" + uleb(len(exp)) + exp
            done = True
        out += bytes([sid]) + uleb(len(body)) + body
    return bytes(out), data_end


# ------------------------------------------------------------------ la page
def gains(src, dst):
    g = {}
    for line in open(src, encoding="utf-8"):
        d = json.loads(line)
        g[d["i"]] = round(256 * min(4.0, max(0.2, TARGET_RMS / max(d["rms"], 1)), 48000 / max(d["peak"], 1)))
    json.dump(g, open(dst, "w", encoding="utf-8"))


def names(var, path):
    """une liste de noms écrite en C : static const char *const VAR[] = {"A", "B"};"""
    s = open(os.path.join(liste.ROOT, path), encoding="utf-8").read()
    return re.findall(r'"([^"]*)"', re.search(var + r"\[\] = \{(.*?)\};", s, re.S).group(1))


def page(d):
    liste.build()
    wasm, end = link(open(os.path.join(d, "web.o"), "rb").read())
    keep = ("key", "name", "type", "fam", "phrase", "text", "pots", "view", "list")
    src = open(os.path.join(HERE, "machine.c"), encoding="utf-8").read()
    params = re.findall(r"M_(\w+)", re.sub(r"/\*.*?\*/", "", src[src.index("    M_A, M_B"):src.index("M_NPARAM")], flags=re.S))
    eng, par = "firmware/src/eng_sfx.c", "firmware/src/params.c"
    data = dict(T=[{k: a[k] for k in keep} for a in liste.T], K=[{k: a[k] for k in keep} for a in liste.K], params=params,
                pn=dict(A=["A", "B", "C"], C=["CA", "CB", "CC"]), font=json.load(open(os.path.join(HERE, "tiny5.json"), encoding="utf-8")),
                names=dict(mod=names("N_SFX_MOD", eng), filt=names("N_SFX_FILT", eng), vari=names("N_SFX_ALGO", eng), tag=names("N_SFX_TAG", eng),
                           lfo=names("N_LWAVE", par), arp=names("N_AMODE", par), div=["1/8", "1/16", "1/32", "8T", "16T", "32T"]),
                heap=(end + 15) & ~15, wasm=base64.b64encode(wasm).decode())
    s = open(os.path.join(HERE, "maquette.html"), encoding="utf-8").read()
    out = os.path.join(d, "maquette.html")
    open(out, "w", encoding="utf-8").write(s.replace("/*DATA*/null", json.dumps(data, ensure_ascii=False).replace("</", "<\\/")))
    print("-> %s (%d Ko, sans connexion ni serveur)" % (out, os.path.getsize(out) // 1024))
    # la page d'écoute : le même moteur, un son et une fiche par algo
    algos = []
    for i, a in enumerate(liste.T + liste.K):
        c = fiches.F[a["key"]]
        r = next(x for x in a["list"] if x[0] == c["son"])
        algos.append(dict(n=i + 1, name=a["name"], compo=a.get("kind", 0), fam=a["fam"].lower(), an=c["an"], auteur=c["auteur"], texte=c["texte"], pots=a["pots"],
                          sources=c["sources"], son=r[0], row=r[2], p=r[3] if len(r) > 3 else None, avec=liste.T[r[4]]["name"] if len(r) > 4 else None))
    mot = s[s.index("/* ================================================================ le moteur"):s.index("/* ---- fin du moteur")]
    if os.environ.get("ALG_ESSAIS"):                    # les timbres à l'écoute : tous leurs presets, et les 3 potards
        algos = [dict(x, sons=[dict(n=r[0], row=r[2], p=o[1]) for r, o in zip(a["list"], a["own"])]) for x, a in zip(algos, liste.T) if a["key"] in liste.NOUVEAUX]
    mini = dict(algos=algos, params=params, pn=data["pn"], heap=data["heap"], wasm=data["wasm"])
    nom = "nouveaux.html" if os.environ.get("ALG_ESSAIS") else "ecoute.html"
    e = open(os.path.join(HERE, nom), encoding="utf-8").read().replace("/*MOTEUR*/", mot)
    out = os.path.join(d, nom)
    open(out, "w", encoding="utf-8").write(e.replace("/*DATA*/null", json.dumps(mini, ensure_ascii=False).replace("</", "<\\/")))
    print("-> %s" % out)


if __name__ == "__main__":
    {"gains": lambda: gains(*sys.argv[2:4]), "page": lambda: page(sys.argv[2])}[sys.argv[1]]()
