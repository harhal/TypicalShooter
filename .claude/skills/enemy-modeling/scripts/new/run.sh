# new/run.sh <enemy.json> <file.blend> <out folder> check | caps [bones [objects]] | view [clip frames [azimuths]] | clips | export
# Runs from the skill folder as it is and never saves the .blend.
B="${BLENDER_BIN:-$HOME/Apps/blender-5.3.1-windows-x64/blender.exe}"; H="$(cygpath -m "$(cd "$(dirname "$0")" && pwd)")"; export PYTHONDONTWRITEBYTECODE=1
J="$(cygpath -m "$(realpath "$1")")"; F="$2"; mkdir -p "$3"; O="$(cygpath -m "$(realpath "$3")")"; s="$4"; shift 4
case $s in check|clips) A=("$J");; caps) A=("$J" "$@");; view) A=("$J" "$O/view${1:+_$1}.png" "$@");; export) A=("$J" "$O" "$@");; *) sed -n 2,3p "$0"; exit 1;; esac
"$B" -b "$F" --python-exit-code 1 --python "$H/$s.py" -- "${A[@]}" 2>&1 | grep -aE '^##|^ +"|^}|Error|line [0-9]'; exit ${PIPESTATUS[0]}
