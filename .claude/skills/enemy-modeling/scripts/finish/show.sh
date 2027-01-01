# finish/show.sh <Enemy> <name:azimuth:elevation:x,y,z:size> ...: sheet out/<Enemy>/cmp.png, before above, after below
#   GEO=full: with the hair cards; TW=620: width of a picture; OLD=1: render the "before" row again
. "$(dirname "$0")/../env.sh"
W="$EN/finish"; N="${1:?enemy}"; shift; D="$W/out/$N"; n=(); o=(); miss=
"$B" -b --python "$W/look.py" -- "$D/${GEO:-geo}.blend" $N "$D" "$D/new" "$@" 2>&1 | grep -E "Error|line "
for v in "$@"; do k=${v%%:*}; n+=("$D/new_$k.png"); o+=("$D/old_$k.png"); [ -f "$D/old_$k.png" ] || miss=1; done
[ -z "$miss$OLD" ] || "$B" -b --python "$W/look.py" -- "$W/orig/$N/$N.blend" $N - "$D/old" "$@" 2>&1 | grep -E "Error|line "
"$PY" "$W/tile.py" "$D/cmp.png" ${#n[@]} ${TW:-620} "${o[@]}" "${n[@]}"; echo "$D/cmp.png"
