#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Julien Salies
"""Page d'écoute et de décision : UN fichier HTML autonome (les sons sont dedans), à ouvrir dans n'importe quel
navigateur, sur le Mac comme sur un PC Windows, sans serveur ni connexion.

Pour chaque son : un lecteur, l'ancienne version s'il y en a une (comparaison avant / après), trois choix
(GARDER, À RETRAVAILLER, RETIRER) et un commentaire. Les choix restent dans le navigateur (localStorage) ;
le bouton « Copier mes choix » donne un texte à coller dans la conversation avec Claude.

    proto/sfx_run.sh                    # d'abord : écrit build/proto/sfx/*.wav
    python3 proto/ecoute.py             # -> build/proto/ecoute.html
    python3 proto/ecoute.py --spec mon_ecoute.json --out build/proto/autre.html

Le contenu de la page (sections, sons, textes, choix) vient de SPEC ci-dessous, ou d'un fichier JSON de même
forme (--spec) : c'est ce fichier qu'on change pour chaque nouvelle décision.
  "id"        identifie la page : les choix enregistrés lui sont attachés (changer d'id = repartir de zéro)
  "choices"   les boutons proposés pour chaque son (facultatif)
  "sections"  liste de {"title", "note"?, "items": [{"name", "wav", "desc"?, "before"?}]}
              wav / before : chemins relatifs à la racine du dépôt ; "*" dans le nom est permis (sfx_*_CRI.wav)
"""
import argparse
import base64
import glob
import html
import json
import os
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
NEW = "build/proto/sfx/sfx_*_{}.wav"
OLD = "build/proto/ref/avant-tri/sfx_*_{}.wav"   # les WAV d'avant les retouches du 2026-12-21


def item(name, desc="", before=True):
    it = {"name": name.replace("_", " "), "wav": NEW.format(name), "desc": desc}
    if before:
        it["before"] = OLD.format(name)
    return it


# 7e tour (2026-12-21) : les deux sons encore « à retravailler », pour décider quoi en faire.
# Tours précédents : toxic-2026-12-18, toxic-2026-12-21, toxic-2026-12-21b à -21e.
SPEC = {
    "id": "toxic-2026-12-21f",
    "title": "TOXIC — 7e tour : BANSHEE et REL OPEN",
    "intro": "Les deux sons encore à retravailler, tels qu'ils sont aujourd'hui. Écoute, puis dis en un mot ce "
             "qu'il faut en faire (ou RETIRER), et « Copier mes choix ».",
    "choices": ["GARDER", "À RETRAVAILLER", "RETIRER"],
    "sections": [
        {"title": "BANSHEE (cri, filtre BP)", "note": "« Avant » = la version du 1er tour (longue, tenue).",
         "items": [
            {"name": "BANSHEE", "wav": "build/proto/sfx/sfx_*_BANSHEE.wav",
             "before": "build/proto/ref/avant-tri/sfx_*_BANSHEE.wav",
             "desc": "cri qui ondule (SIREN ±4 demi-tons, ~2,8 Hz), court, MONO, peu de réverbe"},
        ]},
        {"title": "REL OPEN (sweep au lâcher)", "note": "La note tient pendant l'appui ; au lâcher (1,5 s et 3,7 s) "
             "le FILTRE s'ouvre, la note ne change pas. Trois versions du découpage.", "items": [
            {"name": "REL OPEN", "wav": "build/proto/sfx/sfx_*_REL_OPEN.wav",
             "desc": "découpage rapide complet (SLICER 1/32)"},
            {"name": "REL OPEN LISSE", "wav": "build/proto/sfx/sfx_var_REL_OPEN_LISSE.wav",
             "desc": "sans découpage"},
            {"name": "REL OPEN LÉGER", "wav": "build/proto/sfx/sfx_var_REL_OPEN_LEGER.wav",
             "desc": "découpage léger (les pas fermés baissent le son à 60 %)"},
        ]},
    ],
}


def find(pattern):
    hits = sorted(glob.glob(os.path.join(ROOT, pattern)))
    return hits[0] if hits else None


def data_uri(path):
    with open(path, "rb") as f:
        return "data:audio/wav;base64," + base64.b64encode(f.read()).decode("ascii")


PAGE = """<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>{title}</title>
<style>
:root{{--bg:#080104;--v1:#CB00F5;--v2:#8A2BE2;--v2d:#421468;--txt:#eee;--dim:#999}}
*{{box-sizing:border-box}}
body{{background:var(--bg);color:var(--txt);font:15px system-ui,-apple-system,"Segoe UI",sans-serif;max-width:860px;margin:0 auto;padding:20px 16px 40px}}
h1{{color:var(--v1);letter-spacing:2px;margin:0 0 6px}}
.intro{{color:var(--dim);margin:0 0 18px}}
h2{{color:var(--v2);font-size:17px;margin:30px 0 2px;border-bottom:1px solid var(--v2d);padding-bottom:4px}}
.note{{color:var(--dim);font-size:13px;margin:4px 0 8px}}
.it{{border:1px solid var(--v2d);border-radius:8px;padding:10px 12px;margin:10px 0;transition:border-color .15s}}
.it.c0{{border-color:#2fbf71}}.it.c1{{border-color:#e0a030}}.it.c2{{border-color:#d0405a}}
.top{{display:flex;align-items:center;gap:12px;flex-wrap:wrap}}
.name{{font-weight:700;color:#E040FB;min-width:96px}}
.desc{{color:var(--dim);font-size:13px;flex:1;min-width:200px}}
.pl{{display:flex;gap:14px;flex-wrap:wrap;margin:8px 0}}
/* nos propres boutons de lecture : les lecteurs natifs changent d'un navigateur à l'autre (Safari) */
.pl button{{background:#1d0a19;color:var(--txt);border:1px solid var(--v2);border-radius:8px;padding:9px 16px;font:inherit;font-size:14px;cursor:pointer;min-width:150px;text-align:left}}
.pl button.playing{{background:var(--v1);border-color:var(--v1);color:#fff}}
audio{{display:none}}
.ch{{display:flex;gap:8px;flex-wrap:wrap;align-items:center}}
.ch button{{background:transparent;color:var(--txt);border:1px solid var(--v2);border-radius:16px;padding:5px 12px;font:inherit;font-size:13px;cursor:pointer}}
.ch button.on{{background:var(--v2);border-color:var(--v1);color:#fff}}
.ch input{{flex:1;min-width:180px;background:#14060f;color:var(--txt);border:1px solid var(--v2d);border-radius:6px;padding:6px 8px;font:inherit;font-size:13px}}
.bar{{margin-top:28px;background:#120610;border:1px solid var(--v2d);border-radius:8px;padding:12px 16px;display:flex;gap:12px;align-items:center;justify-content:center;flex-wrap:wrap}}
.bar button{{background:var(--v1);color:#fff;border:0;border-radius:6px;padding:8px 14px;font:inherit;font-weight:600;cursor:pointer}}
.bar button.sec{{background:transparent;border:1px solid var(--v2);font-weight:400}}
#count{{color:var(--dim);font-size:13px}}
#out{{display:none;width:100%;max-width:860px;height:140px;background:#14060f;color:var(--txt);border:1px solid var(--v2);font:12px ui-monospace,monospace}}
</style></head><body>
<h1>{title}</h1><p class="intro">{intro}</p>
{body}
<div class="bar"><span id="count"></span><button id="copy">Copier mes choix</button>
<button class="sec" id="dl">Télécharger (.txt)</button><button class="sec" id="reset">Tout effacer</button>
<textarea id="out" readonly></textarea></div>
<script>
const PAGE_ID = {page_id}, CHOICES = {choices}, KEY = "ecoute:" + PAGE_ID;
let st = {{}};
try {{ st = JSON.parse(localStorage.getItem(KEY) || "{{}}"); }} catch (e) {{}}
const save = () => {{ try {{ localStorage.setItem(KEY, JSON.stringify(st)); }} catch (e) {{}} paint(); }};
const items = [...document.querySelectorAll(".it")];
function paint() {{
  let n = 0;
  for (const el of items) {{
    const s = st[el.dataset.k] || {{}};
    el.className = "it" + (s.c != null ? " c" + s.c : "");
    el.querySelectorAll(".ch button").forEach((b, i) => b.classList.toggle("on", s.c === i));
    const inp = el.querySelector("input"); if (document.activeElement !== inp) inp.value = s.t || "";
    if (s.c != null) n++;
  }}
  document.getElementById("count").textContent = n + " / " + items.length + " choisis";
}}
for (const el of items) {{
  const k = el.dataset.k;
  el.querySelectorAll(".ch button").forEach((b, i) => b.onclick = () => {{
    st[k] = st[k] || {{}}; st[k].c = st[k].c === i ? null : i; save(); }});
  el.querySelector("input").oninput = e => {{ st[k] = st[k] || {{}}; st[k].t = e.target.value; save(); }};
}}
/* La barre du bas est fixe : sa hauteur change (retour à la ligne, zone de texte de « Copier »).
   La marge du bas de la page la suit, pour que les derniers sons ne passent jamais dessous. */
/* lecture : un bouton par son ; un clic lance (depuis le début), un 2e clic arrête ; un seul son à la fois */
const plays = [...document.querySelectorAll(".pl button")];
const label = b => b.dataset.l;
function stopAll(except) {{
  for (const b of plays) if (b !== except) {{ const a = b.nextElementSibling; a.pause(); b.classList.remove("playing"); b.textContent = "▶ " + label(b); }}
}}
for (const b of plays) {{
  const a = b.nextElementSibling;
  b.textContent = "▶ " + label(b);
  b.onclick = () => {{
    if (!a.paused) {{ stopAll(null); return; }}
    stopAll(b); a.currentTime = 0;
    a.play().then(() => {{ b.classList.add("playing"); b.textContent = "■ " + label(b); }})
            .catch(err => {{ b.textContent = "⚠ " + label(b) + " (lecture impossible)"; console.error(err); }});
  }};
  a.onended = () => {{ b.classList.remove("playing"); b.textContent = "▶ " + label(b); }};
}}
function text() {{
  const L = ["Choix — " + document.title + " (" + PAGE_ID + ")"];
  let sec = null;
  for (const el of items) {{
    if (el.dataset.s !== sec) {{ sec = el.dataset.s; L.push("", "## " + sec); }}
    const s = st[el.dataset.k] || {{}};
    L.push("- " + el.dataset.k + " : " + (s.c != null ? CHOICES[s.c] : "(pas choisi)") + (s.t ? " — " + s.t : ""));
  }}
  return L.join("\\n");
}}
document.getElementById("copy").onclick = async () => {{
  const t = text(), o = document.getElementById("out");
  try {{ await navigator.clipboard.writeText(t); document.getElementById("copy").textContent = "Copié !";
        setTimeout(() => document.getElementById("copy").textContent = "Copier mes choix", 1500); }}
  catch (e) {{ o.style.display = "block"; o.value = t; o.select(); }}
}};
document.getElementById("dl").onclick = () => {{
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([text()], {{type: "text/plain"}}));
  a.download = "choix-" + PAGE_ID + ".txt"; a.click();
}};
document.getElementById("reset").onclick = () => {{ if (confirm("Effacer tous les choix de cette page ?")) {{ st = {{}}; save(); }} }};
paint();
</script></body></html>
"""


def build(spec):
    esc = html.escape
    parts, missing = [], []
    for sec in spec["sections"]:
        parts.append(f'<h2>{esc(sec["title"])}</h2>')
        if sec.get("note"):
            parts.append(f'<p class="note">{esc(sec["note"])}</p>')
        for it in sec["items"]:
            wav = find(it["wav"])
            if not wav:
                missing.append(it["wav"])
                continue
            players = f'<button data-l="maintenant"></button><audio preload="none" src="{data_uri(wav)}"></audio>'
            if it.get("before"):
                old = find(it["before"])
                if old:
                    players += f'<button data-l="avant"></button><audio preload="none" src="{data_uri(old)}"></audio>'
                else:
                    missing.append(it["before"])
            buttons = "".join(f"<button>{esc(c)}</button>" for c in spec["choices"])
            parts.append(
                f'<div class="it" data-k="{esc(it["name"])}" data-s="{esc(sec["title"])}"><div class="top">'
                f'<span class="name">{esc(it["name"])}</span><span class="desc">{esc(it.get("desc", ""))}</span></div>'
                f'<div class="pl">{players}</div>'
                f'<div class="ch">{buttons}<input placeholder="un mot ? (trop fort, plus long, plus aigu…)"></div></div>')
    page = PAGE.format(title=esc(spec["title"]), intro=esc(spec.get("intro", "")), body="\n".join(parts),
                       page_id=json.dumps(spec["id"]), choices=json.dumps(spec["choices"], ensure_ascii=False))
    return page, missing


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--spec", help="fichier JSON décrivant la page (par défaut : les presets de TOXIC)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build/proto/ecoute.html"))
    a = ap.parse_args()
    spec = SPEC
    if a.spec:
        with open(a.spec, encoding="utf-8") as f:
            spec = json.load(f)
    spec.setdefault("choices", SPEC["choices"])
    page, missing = build(spec)
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write(page)
    for m in missing:
        print("absent (lancer proto/sfx_run.sh ?) :", m, file=sys.stderr)
    print(f"-> {a.out}  ({os.path.getsize(a.out) / 1e6:.1f} Mo)")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
