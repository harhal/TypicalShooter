# sourced by every runner: where things are on this machine; any of these may be set beforehand
EN="${EN:-$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)}"; EN="$(cygpath -m "$EN")"
PROJ="${PROJ:-$(cat "$EN/project.txt" 2>/dev/null)}"; ART="$PROJ/SourceArt/Characters"
B="${BLENDER_BIN:-$HOME/Apps/blender-5.3.1-windows-x64/blender.exe}"
UE="${UE:-/c/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64}"
MPFB="${MPFB:-$(cygpath -m "$HOME/Apps/mpfb-2.0.18/profile")}"
PY="$EN/venv/Scripts/python.exe"; export EN PROJ PYTHONDONTWRITEBYTECODE=1
[ -n "$PROJ" ] || { echo "Run setup.sh first: the scripts work from a folder outside the repository"; exit 1; }
