#!/usr/bin/env bash
# setup_mac.sh — installe tout ce qu'il faut pour compiler le firmware FM-1
# (fork de Felucca) sur macOS. À lancer depuis la racine du dépôt :
#
#     ./setup_mac.sh            # installe les prérequis + premier build + tests
#     ./setup_mac.sh --no-build # installe seulement les prérequis
#
# Le script peut être relancé sans risque : ce qui est déjà installé est sauté.
#
# Variables optionnelles :
#   AC79_SDK         dossier du SDK JieLi AC79   (défaut : ~/fw-AC79_AIoT_SDK)
#   AC79_SDK_URL     dépôt git du SDK            (défaut : Gitee Jieli-Tech, voir BUILDING.md)
#   JIELI_TOOLCHAIN  dossier de la toolchain     (défaut : ~/.jieli/toolchain)

set -euo pipefail

AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
AC79_SDK_URL="${AC79_SDK_URL:-https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git}"
AC79_SDK_TAG="AC79NN_SDK_V1.2.1_2023-12-13"
DO_BUILD=1
[[ "${1:-}" == "--no-build" ]] && DO_BUILD=0

bold()  { printf '\n\033[1m==> %s\033[0m\n' "$*"; }
ok()    { printf '    \033[32m✓\033[0m %s\n' "$*"; }
warn()  { printf '    \033[33m!\033[0m %s\n' "$*"; }
fail()  { printf '\n\033[31m✗ %s\033[0m\n' "$*" >&2; exit 1; }

# --- 0. Vérifications de base -----------------------------------------------
bold "Vérifications"
[[ "$(uname -s)" == "Darwin" ]] || fail "Ce script est prévu pour macOS."
[[ -f build.sh && -d firmware ]] || fail "Lance ce script depuis la racine du dépôt (là où se trouve build.sh)."
case "$PWD" in
  /Users/*) ok "Dépôt sous /Users (Docker peut y accéder)" ;;
  *) fail "Le dépôt doit être sous /Users pour que Docker puisse le partager (ici : $PWD)." ;;
esac

# --- 0b. Sous-modules (firmware/bsp, firmware/engines) ----------------------
bold "Sous-modules git"
if [[ -z "$(ls -A firmware/bsp 2>/dev/null)" || -z "$(ls -A firmware/engines 2>/dev/null)" ]]; then
  git submodule update --init || fail "Impossible de récupérer les sous-modules (réseau ?)."
  ok "Sous-modules récupérés"
else
  ok "Sous-modules déjà présents"
fi

# --- 1. Outils en ligne de commande Xcode (git, clang de base) --------------
bold "Outils de développement Apple"
if xcode-select -p >/dev/null 2>&1; then
  ok "Command Line Tools présents"
else
  warn "Installation des Command Line Tools (une fenêtre va s'ouvrir)…"
  xcode-select --install || true
  fail "Termine l'installation dans la fenêtre, puis relance ce script."
fi

# --- 2. Rosetta (Mac Apple Silicon uniquement) ------------------------------
if [[ "$(uname -m)" == "arm64" ]]; then
  bold "Rosetta (la toolchain JieLi est en x86-64)"
  if /usr/bin/pgrep -q oahd 2>/dev/null || arch -x86_64 /usr/bin/true 2>/dev/null; then
    ok "Rosetta déjà installé"
  else
    softwareupdate --install-rosetta --agree-to-license
    ok "Rosetta installé"
  fi
fi

# --- 3. Homebrew ------------------------------------------------------------
bold "Homebrew"
if ! command -v brew >/dev/null 2>&1; then
  # emplacements habituels si brew est installé mais pas dans le PATH
  for b in /opt/homebrew/bin/brew /usr/local/bin/brew; do
    [[ -x "$b" ]] && eval "$("$b" shellenv)" && break
  done
fi
if command -v brew >/dev/null 2>&1; then
  ok "Homebrew présent"
else
  warn "Homebrew absent : installation (mot de passe administrateur demandé)…"
  /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
  for b in /opt/homebrew/bin/brew /usr/local/bin/brew; do
    [[ -x "$b" ]] && eval "$("$b" shellenv)" && break
  done
  command -v brew >/dev/null 2>&1 || fail "Homebrew n'est pas dans le PATH. Ouvre un nouveau terminal et relance."
  ok "Homebrew installé"
fi

# --- 4. Python 3 + Pillow ---------------------------------------------------
bold "Python 3 + Pillow + fontTools"
command -v python3 >/dev/null 2>&1 || brew install python
ok "python3 : $(python3 --version 2>&1)"
# Pillow et fontTools servent à rastériser la police et les icônes au build (BUILDING.md).
for mod_pkg in "PIL:pillow" "fontTools:fonttools"; do
  mod="${mod_pkg%%:*}"; pkg="${mod_pkg##*:}"
  if python3 -c "import $mod" 2>/dev/null; then
    ok "$pkg déjà installé"
  else
    python3 -m pip install --user --quiet "$pkg" 2>/dev/null \
      || python3 -m pip install --user --quiet --break-system-packages "$pkg" 2>/dev/null \
      || brew install "$pkg"
    python3 -c "import $mod" 2>/dev/null || fail "Impossible d'installer $pkg pour $(command -v python3)."
    ok "$pkg installé"
  fi
done

# mido + python-rtmidi : seulement pour tools/fm1_install.py. Pas bloquant : l'installeur web s'en passe.
if python3 -c "import mido, rtmidi" 2>/dev/null; then
  ok "mido et python-rtmidi déjà installés"
elif python3 -m pip install --user --quiet --break-system-packages mido python-rtmidi 2>/dev/null \
     && python3 -c "import mido, rtmidi" 2>/dev/null; then
  ok "mido et python-rtmidi installés"
else
  warn "python-rtmidi ne s'installe pas avec ce Python : utilise l'installeur web (Chrome), voir la fin."
fi

# --- 5. Docker Desktop -------------------------------------------------------
bold "Docker Desktop"
if [[ -d "/Applications/Docker.app" ]] || command -v docker >/dev/null 2>&1; then
  ok "Docker Desktop présent"
else
  brew install --cask docker-desktop
  ok "Docker Desktop installé"
fi
if ! docker info >/dev/null 2>&1; then
  warn "Démarrage de Docker Desktop (accepte les conditions à la première ouverture)…"
  open -a Docker || true
  for i in $(seq 1 60); do
    docker info >/dev/null 2>&1 && break
    sleep 3
  done
fi
docker info >/dev/null 2>&1 || fail "Docker ne répond pas. Ouvre Docker Desktop, attends qu'il soit prêt, puis relance."
ok "Docker répond"
warn "Téléchargement de l'image Linux utilisée pour le build…"
docker pull --platform linux/amd64 debian:bookworm-slim >/dev/null
ok "Image debian:bookworm-slim (amd64) prête"

# --- 6. Toolchain JieLi -----------------------------------------------------
bold "Toolchain JieLi pi32v2"
TC="${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain}"
if [[ -d "$TC" && -n "$(ls -A "$TC" 2>/dev/null)" ]]; then
  ok "Toolchain déjà présente dans $TC"
else
  [[ -x tools/get_toolchain.sh ]] || chmod +x tools/get_toolchain.sh
  tools/get_toolchain.sh
  ok "Toolchain installée"
fi

# --- 7. SDK JieLi AC79 -------------------------------------------------------
bold "SDK JieLi AC79 ($AC79_SDK_TAG)"
if [[ -d "$AC79_SDK/.git" || -d "$AC79_SDK/cpu" ]]; then
  ok "SDK déjà présent dans $AC79_SDK"
else
  if ! git clone --depth 1 --branch "$AC79_SDK_TAG" "$AC79_SDK_URL" "$AC79_SDK"; then
    fail "Échec du clonage du SDK depuis $AC79_SDK_URL.
   Vérifie l'URL exacte dans BUILDING.md, puis relance avec :
   AC79_SDK_URL=<url> ./setup_mac.sh"
  fi
  ok "SDK cloné dans $AC79_SDK"
fi
for f in cpu/wl82/tools/uboot.boot; do
  [[ -e "$AC79_SDK/$f" ]] && ok "Trouvé : $f" || warn "Fichier attendu absent : $AC79_SDK/$f (voir BUILDING.md)"
done

# --- 8. Premier build + tests -----------------------------------------------
if [[ "$DO_BUILD" == 1 ]]; then
  bold "Premier build"
  export AC79_SDK
  ./build.sh
  [[ -f build/felucca.fwsc ]] && ok "build/felucca.fwsc produit" || warn "Paquet .fwsc introuvable dans build/ (regarde la sortie ci-dessus)"
  bold "Tests"
  tests/run_tests.sh && ok "Tests OK"
fi

bold "Terminé 🎛"
cat <<EOF
    Prochaines étapes :
      - Infos sur le FM-1 branché :   python3 tools/fm1_install.py --info
      - Installer ton build :         python3 tools/fm1_install.py build/felucca.fwsc
      - Ou par Chrome :               python3 web/make_site.py build/felucca.fwsc dev /tmp/felucca-site
                                      python3 -m http.server -d /tmp/felucca-site 8000
                                      puis http://localhost:8000/webapp/installer/
      - Retour arrière : « Return to official V15 », ou OCT− maintenu à l'allumage (secours USB).
EOF
