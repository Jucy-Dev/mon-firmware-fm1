#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""Ce que montre GitHub : docs/sons/NN-nom.mp3, un extrait par algo joué par le vrai moteur, et docs/index.html, la page d'écoute.

    proto/maquette/faire.sh site        (ou : python3 proto/maquette/sons.py DOSSIER, là où sont presets.h et les tables)

Demande le compilateur du Mac et ffmpeg (brew install ffmpeg).
"""
import html
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import fiches
import liste

SEC = 9


def nom(a):
    return "%02d-%s.mp3" % (a["num"], a["name"].lower())


def page():
    """docs/index.html : un lecteur et une fiche par algo, avec le style de ecoute.html"""
    e = html.escape
    css = re.search(r"<style>.*?</style>", open(os.path.join(liste.ROOT, "proto/maquette/ecoute.html"), encoding="utf-8").read(), re.S).group(0)
    css = css.replace("</style>", "article{grid-template-columns:minmax(0,1fr)}audio{width:100%;max-width:520px;height:40px;margin:4px 0 12px}</style>")
    out = ""
    fam = ""
    for a in (liste.T[i] for i in liste.RANGS):
        if a["fam"] != fam:
            fam = a["fam"]
            out += "<h2>%s</h2>\n" % {"LEAD": "Leads", "NAPPE": "Nappes", "METAL": "Métal", "FX": "Bruitages et FX"}[fam]
        c = fiches.F[a["key"]]
        r = next(x for x in a["list"] if x[0] == c["son"])
        son = "Preset %s" % r[0]
        src = "".join("<li>%s</li>" % ('<a href="%s">%s</a>' % (e(u), e(t)) if u else e(t)) for t, u in c["sources"])
        out += ('<article id="%s"><div><h3>%02d %s</h3><p class="who">%s<span>, %s</span></p><audio controls preload="none" src="sons/%s" aria-label="Écouter %s"></audio>'
                           '<p class="txt">%s</p><p class="small">%s. Réglages : %s.</p><ul class="small">%s</ul></div></article>\n') % (
            a["name"].lower(), a["num"], a["name"], e(c["auteur"]), e(c["an"]), nom(a), a["name"], e(c["texte"]), son, ", ".join(a["pots"]), src)
    s = ('<!DOCTYPE html>\n<html lang="fr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">\n'
         "<title>Les 34 algos du FM-1</title>\n%s</head><body><main><h1>Les 34 algos du FM-1</h1>"
         '<p class="dim">Un extrait et une explication par algo. <a href="webapp/installer/">Installer sur le FM-1</a></p>\n%s</main>\n'
         '<script>document.addEventListener("play", e => document.querySelectorAll("audio").forEach(a => a !== e.target && a.pause()), true)</script></body></html>\n')
    open(os.path.join(liste.ROOT, "docs/index.html"), "w", encoding="utf-8").write(s % (css, out))


def main():
    d, out = sys.argv[1], os.path.join(liste.ROOT, "docs/sons")
    exe = os.path.join(d, "sons")
    os.makedirs(out, exist_ok=True)
    subprocess.run(["cc", "-std=c99", "-O2", "-Wall", "-Wno-unused-function", "-Wno-unused-const-variable", "-I", d, "-o", exe,
                    os.path.join(liste.ROOT, "proto/maquette/sons.c")], check=True)
    liste.build()

    def one(a):
        r = next(x for x in a["list"] if x[0] == fiches.F[a["key"]]["son"])
        raw = subprocess.run([exe, str(r[2]), str(SEC)], check=True, stdout=subprocess.PIPE).stdout
        f = os.path.join(out, nom(a))
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", "44100", "-ac", "2", "-i", "-",
                        "-af", "afade=t=out:st=%s:d=1.2,loudnorm=I=-16:TP=-1.5" % (SEC - 1.2), "-ar", "44100", "-b:a", "128k",
                        "-metadata", "title=%s" % a["name"], f], input=raw, check=True)
        return f
    with ThreadPoolExecutor(6) as ex:
        fs = list(ex.map(one, liste.T))
    for f in set(os.listdir(out)) - set(map(os.path.basename, fs)):     # un algo renommé, déplacé ou retiré
        if re.fullmatch(r"\d\d-\w+\.mp3", f):
            print("à retirer à la main, plus aucun algo ne l'utilise : docs/sons/" + f)
    page()
    print("%d extraits, %d Ko" % (len(fs), sum(map(os.path.getsize, fs)) // 1024))


if __name__ == "__main__":
    main()
