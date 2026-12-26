#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""Refait les images de docs/interface/img/ depuis la maquette (après faire.sh). Demande Google Chrome et Pillow.

    captures.py [DOSSIER]      DOSSIER : docs/interface/img par défaut

Chaque écran est dessiné par un Chrome sans fenêtre (4 à la fois), lu dans le canevas 240 x 240, puis agrandi exactement deux fois.
"""
import base64
import io
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, sys.argv[1] if len(sys.argv) > 1 else "docs/interface/img")
CHROME = os.environ.get("CHROME", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome")
SRC = open(os.path.join(ROOT, "build/proto/maquette/maquette.html"), encoding="utf-8").read()
FRAME = "#600170"                                       # le violet principal sombre (charte, § 1)

SEQ = "page=seq&foc=1&set=LEN:2,GATE:70"
ECRANS = {
    "00-accueil": "sel=4", "01-accueil-nappe": "sel=25", "02-accueil-metal": "sel=29",
    "03-popup-algo": "sel=4&pop=algo",
    "04-popup-preset": "sel=4&p=1&page=filt&pop=preset&set=FTYPE:0,CUT:70,RESO:90",
    "05-algo": "page=algo&foc=1", "06-mod": "page=mod&foc=1&set=MTYPE:1,MAMT:100,MSPEED:40,MSHAPE:30",
    "07-mix": "page=mix&set=OSC:110,NOISE:30,RING:70,ROUGH:45",
    "08-filt": "page=filt&foc=4&set=FTYPE:0,CUT:70,RESO:90,FENV:60,FDEC:50,ACC:64",
    "09-env": "page=env&foc=3&set=ATK:20,DEC:60,SUS:70,REL:80",
    "10-lfo": "page=lfo&foc=2&set=LRATE:40,LDEPTH:100,LDEST:2,LWAVE:0",
    "11-fx": "page=fx&set=DRIVE:80,CRUSH:0,DELAY:50,REVERB:70",
    "12-slice": "page=slice&foc=1&set=SLMODE:1,SLPAT:3,SLDEPTH:100",
    "13-prst": "page=prst&foc=2&set=VOLUME:100,VMODE:1,SPREAD:90",
    "14-arp": "page=arp&set=AMODE:3,AOCT:2,AGATE:60",
    "16-step": "p=1&page=step&set=LEN:2,STEP:2", "17-step-rec": "page=step&play=0&rec=1&set=LEN:2,STEP:7",
    "18-seq": SEQ, "19-popup-clear": SEQ + "&pop=clear",
    "20-popup-transpose": "page=algo&pop=msg&msg=TRANSPOSE%20%2B5",
}
ACCUEILS = [0, 1, 4, 13, 21, 25, 31, 33]                # ACID FM LOGIC TERRAIN / KARPLUS LORENZ SPIRALE POKEY


def chrome(js, frag, *opts):
    """la page avec un bout de script ou de style en plus ; rend le DOM"""
    with tempfile.TemporaryDirectory() as d:
        page = os.path.join(d, "m.html")
        with open(page, "w", encoding="utf-8") as f:
            f.write(SRC.replace("</body></html>", js + "</body></html>"))
        r = subprocess.run([CHROME, "--headless", "--disable-gpu", "--no-first-run", "--hide-scrollbars", "--user-data-dir=" + d + "/p",
                            "--virtual-time-budget=1500", *opts, "file://" + page + "#" + frag],
                           capture_output=True, text=True, timeout=60)
        return r.stdout


def images(dom):
    return [Image.open(io.BytesIO(base64.b64decode(x))).convert("RGB") for x in re.findall(r'<pre class="cap">data:image/png;base64,([^<]+)', dom)]


CAP = '<script>const cap = () => document.body.append(el("pre", "cap", cv.toDataURL()));%s</script>'


def ecran(frag):
    im = images(chrome(CAP % "setTimeout(() => { screen(); cap(); }, 600);", frag, "--dump-dom"))
    if len(im) != 1:
        raise SystemExit(f"capture ratée : {frag}")
    return im[0]


def machine():
    css = ("<style>body{background:#fff}main{padding:0;max-width:none}.top,#zoom,#help{display:none!important}"
           "#stage{display:block;margin:0}#fm{width:664px!important;margin:7px 8px}</style>")
    path = os.path.join(OUT, "machine.png")
    chrome(css, "sel=4", "--window-size=680,424", "--screenshot=" + path)
    Image.open(path).convert("RGB").crop((0, 0, 680, 424)).save(path, optimize=True)


def demarrage():
    im = images(chrome(CAP % "for (let ms = 0; ms <= 3600; ms += 40) { splash(ms); cap(); }", "sel=4", "--dump-dom"))
    im = [i.resize((480, 480), Image.NEAREST).quantize(32, dither=Image.Dither.NONE) for i in im]
    im[0].save(os.path.join(OUT, "demarrage.gif"), save_all=True, append_images=im[1:], duration=40, loop=0, optimize=True)


def main():
    os.makedirs(OUT, exist_ok=True)
    with ThreadPoolExecutor(4) as ex:
        a, b = ex.submit(machine), ex.submit(demarrage)
        pages = {n: ex.submit(ecran, f) for n, f in ECRANS.items()}
        homes = [ex.submit(ecran, f"sel={i}") for i in ACCUEILS]
        for n, f in pages.items():
            f.result().resize((480, 480), Image.NEAREST).save(os.path.join(OUT, n + ".png"), optimize=True)
        w = Image.new("RGB", (1000, 504), FRAME)
        for i, f in enumerate(homes):
            w.paste(f.result(), (8 + i % 4 * 248, 8 + i // 4 * 248))
        w.save(os.path.join(OUT, "accueils.png"), optimize=True)
        a.result()
        b.result()
    print(f"-> {OUT} : {len(ECRANS)} écrans, accueils.png, machine.png, demarrage.gif")


if __name__ == "__main__":
    main()
