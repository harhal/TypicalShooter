# Comic finish

Copies of the scripts that gave the older enemies the look of the office workers. `office-worker-modeling` owns the originals; a fix
made here does not reach it. Look: flat colours, two hard shadow steps, a dark line in the creases, no wear except on boss machines.

Checked 2026-12-31 on the caster: from its older model the steps `prep` to `deliver` gave exactly the textures and triangle count that
are in the game. Not run from this skill: `gen` and `fit` (MPFB face), and a conf by object names for a new model.

```bash
bash setup.sh <scratchpad>/en; export EN=...; cd <scratchpad>/en
FROM=<folder with X.blend and T_X_*.png> bash finish/run.sh X prep     # without FROM: SourceArt/Characters/X
bash finish/run.sh X kinds                                             # then write finish/conf/X.py from conf/_Template.py
bash finish/run.sh X uv raster drape clay bake paint hair deliver      # clay: look at the folds before baking
bash finish/show.sh X full:-30:5:0,0,90:200 face:-20:0:0,0,160:40      # sheet: before above, after below; GEO=full in front shows the hair
```

- `prep` finds out which way the green channel points and turns it to OpenGL for the bake; the result is written as DirectX
  (`"normal": "directx"` in `enemy.json`).
- A piece is a welded shell. `kind(q)` names each; a wrong kind is the usual cause of odd shading. The older confs sort by triangle
  counts and fit only the model version they were written for: for a remodelled enemy write a new conf by object names.
- `uv` keeps the shapes; `gen fit` instead of it puts an MPFB face on a human enemy (`conf/<Enemy>_face.py`, sample HumanResources).
  Run one of the two, once: either rewrites `src.blend`, and everything after it is stale.
- `raster` must say `twice 0` or nearly; overlaps show as paint in the wrong place.
- `drape` takes 2 to 10 minutes a garment and `bake` about 3: run them in the background. `hold` are the neighbours that pin the cloth; a garment that slides off lacks them.
- `SZ=1024 bash finish/run.sh X bake paint` for tries, 4096 for the result.
- `hair` replaces the volumes in `REMOVE` with strand cards from the workers' atlas; `TINT` colours them and must also go into
  `material.hair_tint`.
- `deliver` writes `finish/deliver/X/` (.blend, textures) and `finish/out/X/fbx` (meshes; with hair cards also own LODs).
  Nothing goes to the repository. Copy the .blend and textures to `SourceArt` when the user has accepted them.
- Unreal needs the clips and colliders too: `new/run.sh ... export` from the delivered .blend, then, only for an enemy with hair cards,
  copy `finish/out/X/fbx/*.fbx` over the same folder, so the LODs that thin the hair are used.
- Judge on the sheet at the size the player sees, then the face close. Compare with M2 in ArtDirection.md.
