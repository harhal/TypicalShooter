# finish/run.sh <Enemy> step...: the comic finish of a modelled and rigged enemy (references/finish.md)
#   prep    <folder of the enemy> -> orig/; FROM=<folder> for a new enemy, default SourceArt/Characters/<Enemy>
#   kinds   pieces of the model as conf/<Enemy>.py sorts them: write the conf from this list
#   gen fit MPFB face (conf/<Enemy>_face.py)     uv      new unwrap without a new face     raster  UV overlaps and fill
#   drape   cloth simulation of conf CLOTH       clay    renders of it
#   bake    raw bakes, SZ=4096                   paint   comic textures                    hair    strand cards
#   deliver final .blend, textures, meshes with LODs -> deliver/<Enemy>, out/<Enemy>/fbx; the project is not touched
. "$(dirname "$0")/../env.sh"
W="$EN/finish"; R="$W/orig"; export ATLAS="$R/OfficeWorkers"; N="${1:?enemy}"; shift; D="$W/out/$N"; mkdir -p "$D"; E='Warn|Error|line [0-9]'
need(){ [ -f "$1" ] || { echo "STOPPED: $2 wrote no $1"; exit 1; }; }
for s in "$@"; do SRC="$R/$N/$N.blend"; [ -f "$D/src.blend" ] && [ $s != drape ] && SRC="$D/src.blend"; echo "== $(date +%T) $N $s"
case $s in
prep) F="${FROM:-$ART/$N}"; mkdir -p "$R/$N" "$ATLAS"; cp "$ART"/OfficeWorkers/T_OfficeWorker_Hair_*.png "$ATLAS/"; cp "$F/$N.blend" "$F"/T_"$N"_*.png "$R/$N/"; "$PY" "$W/greens.py" "$R/$N/T_${N}_N.png"
  [ -f "$W/conf/$N.py" ] && echo "conf/$N.py is there: is it for this version of the model?" || echo "no conf/$N.py yet: copy conf/_Template.py";;
kinds) "$B" -b "$SRC" --python "$W/kinds.py" -- $N 2>&1 | grep -aE "^##|$E";;
gen) BLENDER_USER_RESOURCES="$MPFB" timeout 200 "$B" -b --python "$W/face_gen.py" -- $N 2>&1 | grep -aE "FACE|$E"; need "$D/face.npz" gen;;
fit) rm -f "$D/src.blend"; timeout 500 "$B" -b "$R/$N/$N.blend" --python "$W/face_fit.py" -- $N 2>&1 | tee "$D/fit.log" | grep -aE "FITTED|$E" | grep -v Deprec; need "$D/src.blend" fit;;
uv) rm -f "$D/src.blend"; timeout 590 "$B" -b "$R/$N/$N.blend" --python "$W/uvfix.py" -- $N 2>&1 | grep -aE "CHARTS|FITTED|$E" | grep -v Deprec; need "$D/src.blend" uv;;
raster) "$B" -b "$SRC" --python "$W/raster.py" 2>&1 | grep -aE "RASTER|Error";;
drape) for g in $(cd "$W/conf" && "$PY" -c "import $N;print(' '.join(getattr($N,'CLOTH',{})))"); do (rm -f "$W/out/${N}_$g.pkl"; timeout 1500 "$B" -b "$SRC" --python "$W/drape_all.py" -- $N $g 2>&1 | grep -aE "DRAPED|$E"; [ -f "$W/out/${N}_$g.pkl" ] || echo "STOPPED: no cloth $g") & done; wait;;
clay) "$B" -b --python "$W/clay.py" -- $N $(cd "$W/conf" && "$PY" -c "import $N;print(' '.join($N.CLOTH))") 2>&1 | grep -aE "$E" | grep -v Deprec; ls "$W"/out/clay_"$N"_*.png;;
bake) rm -f "$D/geo.blend"; timeout 590 "$B" -b "$SRC" --python "$W/bake.py" -- $N ${SZ:-4096} 2>&1 | grep -aE "DEV|SAVED|$E" | grep -v Deprec; need "$D/geo.blend" bake;;
paint) rm -f "$D/T_${N}_BaseColor.png"; "$PY" "$W/paint.py" $N 2>&1 | tail -3; need "$D/T_${N}_BaseColor.png" paint;;
hair) rm -f "$D/full.blend"; "$B" -b --python "$W/hair.py" -- $N 2>&1 | grep -aE "CARDS|HOST|$E" | grep -v Deprec; need "$D/full.blend" hair;;
deliver) mkdir -p "$W/deliver/$N" "$W/deliver/OfficeWorkers"; cp "$ATLAS"/*.png "$W/deliver/OfficeWorkers/"; rm -f "$W/deliver/$N/$N.blend"; ART="$W/deliver" "$B" -b --python "$W/deliver.py" -- $N 2>&1 | grep -aE "DELIVER|MAXBONES|UNWEIGHTED|IMAGES|$E" | grep -v Deprec; need "$W/deliver/$N/$N.blend" deliver;;
*) echo "no step $s"; exit 1;;
esac; done
