# setup.sh <work folder>: a copy of the scripts outside the repository, with a venv; results in it are kept on a rerun
set -e
H="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$1"; cp -r "$H"/. "$1"/; cygpath -m "$(git -C "$H" rev-parse --show-toplevel)" > "$1/project.txt"
[ -d "$1/venv" ] || { python -m venv "$1/venv"; "$1/venv/Scripts/python.exe" -m pip install -q pillow numpy; }
echo "export EN=\"$(cd "$1" && pwd -W)\""
