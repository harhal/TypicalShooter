---
name: enemy-modeling
description: Take a TypicalShooter enemy from concept art to a working enemy in Unreal - brief and glow colour, model, comic finish, rig, clips for the game states, colliders and weak spots, import, blueprint, animation blueprint, tests. Use when making a new enemy or boss body, or when remodelling, repainting, re-rigging or re-importing an existing one. Not for office workers (office-worker-modeling).
argument-hint: "[<Enemy> [phase]]"
---

# Enemy modeling

One enemy = one `enemy.json` (sample: `examples/CoachAffirmator.json`) that every script reads. Talk to the user in Russian.
Facts live in the docs, this skill only says when to read them and what to run:

| Read | For |
|---|---|
| `Docs/ArtDirection.md` | style, palette, glow colours, reserved colours, triangle budget |
| `Docs/Technical/CharacterPipeline.md`, "Готовые модели: враги", "Грабли" | how the existing bodies were made, known traps |
| `Docs/ContentLayout.md` | where assets go and how they are named |
| `Docs/Features/EnemyHitReactions.md`, `EnemyBehaviorTrees.md`, `EnemyVisuals.md` | hit rocking, trees and abilities, looks |
| a body doc close to the new enemy: `CasterBody.md` (floats, own skeleton), `SummonerBody.md`, `BufferBody.md`, `ScavengerBody.md` (quadruped), `BossCentaur.md` | parts, states, tests to imitate |

`references/rig-and-clips.md`, `references/unreal.md` and `references/finish.md` hold the details of phases 3-6.

## Rules

- A new enemy is a feature: `/feature-workflow` (doc, requirements, tests first, a branch) around these phases. Modelling alone
  needs no branch. Commit, push and pull requests only when the user asks.
- The scripts of this skill are committed: they make source art and import it. Throwaway scripts for one enemy are not.
  Work files stay out of the repository (scratchpad). Into `SourceArt/Characters/<Enemy>/` go only the final `<Enemy>.blend` and
  `T_<Enemy>_{BaseColor,ORM,N}.png`, after the user accepted the look.
- Needs Windows with Git Bash, Python, Blender 5.3.1 and MPFB in `~/Apps`, UE 5.8 (`BLENDER_BIN`, `MPFB`, `UE` point elsewhere), and the
  skill `image-to-3d` for phase 1.
- Unreal is shared with other work on this computer. `ue/run.sh` refuses while an editor or a build runs: wait, never close it.
- Show the user a picture at the gates marked **show**; go on without waiting when the step can be redone, except gate 1.

## Phases

**0. Brief.** Concept, role, size, how it moves, attacks, where it is vulnerable, what falls off or opens. Ask only for what the
concept and the feature doc leave open. Decide:
- *Colour.* Robots and bosses share red and differ by silhouette; any other type gets its own acid hue, 20 degrees or more from
  the other types and away from the colours reserved for the player and pickups (table in ArtDirection.md):
  `python scripts/new/hue.py '#NEW' '#FF1414' ...` prints the distances and the linear value for `Look.Accent`. Glow only on thin
  lines and small zones. Its floor zones, beams and marks use the same colour. The user confirms a new colour.
- *Skeleton.* Human proportions, walks: `SK_Mannequin`, so the common clips work as they are. Otherwise an own `SK_<Enemy>`.
- *Parts.* One skeletal mesh, unless something is hidden, shot off or swapped by the game.

**Gate 1 - show:** the brief in a few lines with colour and silhouette notes. Wait for the user's yes.

**1. Shape.** Skill `image-to-3d`, its phases and gates, with these settings: centimetres (unit scale 0.01), facing -Y, 30 fps, zero
at the bottom of the capsule, up to 175k triangles for the whole enemy, a separate object for every garment, armour group and
hair (`<Enemy>_Shirt`), so the finish can sort them by name. Overlap hidden layers instead of leaving gaps. **Show** clay beside the concept.

**2. Rig.** `references/rig-and-clips.md`. Then fill `enemy.json` and run `check`.

**3. Comic finish.** `references/finish.md`: unwrap, simulated folds, bakes, painted textures, strand hair. **Show** before / after.
A hard-surface robot needs only `uv`, `bake`, `paint`, `deliver`.

**4. Clips.** Every state the game shows has a clip: table in `references/rig-and-clips.md`. `clips` must pass; look at a sheet of
every clip from two sides. **Show** the sheets of attack, stagger and death.

**5. Colliders and weak spots.** `caps` proposes capsules, edit them in the json, `view` shows them over the model.

**6. Unreal.** `references/unreal.md`: trial in `/Game/Developers` first, then the real folders, blueprint graphs, animation
blueprint, behaviour. **Show** a render from the game.

**7. Close.** Tests of `references/unreal.md`, `Docs/ContentLayout.md`, the body doc, `ArtDirection.md` if a colour was added. Remove the
trial folder. Report what was run and what was not.

## Commands

```bash
cd .claude/skills/enemy-modeling/scripts
bash new/run.sh <enemy.json> <file.blend> <out> check                     # units, weights, names, budget, json
bash new/run.sh <enemy.json> <file.blend> <out> caps head,spine_01        # capsules to start from; "-" = all bones; then objects
bash new/run.sh <enemy.json> <file.blend> <out> view                      # colliders and weak spots over the model
bash new/run.sh <enemy.json> <file.blend> <out> view Stagger 0,8,16,42 -35,90
bash new/run.sh <enemy.json> <file.blend> <out> clips                     # floor, jumps, loop gap, ends against Idle
bash new/run.sh <enemy.json> <file.blend> <out> export [--clips-only]     # FBX and colliders.json
bash ue/run.sh <enemy.json> <out> import|abp|setup|check|shot|blueprints|tests
bash setup.sh <work folder>                                               # only for finish/: copy outside the repository, venv
```

`new/` and `ue/` run from the skill folder. `finish/` writes beside itself, so it runs only from the copy made by `setup.sh`.

## enemy.json

- `parts`: mesh name -> Blender objects; the first is the body that carries the physics asset. `components`: component -> mesh, the rest.
- `skeleton`: `null` makes `SK_<name>`; a path uses that skeleton (`SK_Mannequin`).
- `half_height`: the capsule's; the mesh sits that much lower and turns -90.
- `colliders`: bone -> `[from, to, radius]` in Blender cm, reference pose; `X_l` is mirrored to `X_r` when `X_r` is absent.
- `weak_spots`: `location` in Unreal cm from the centre of the capsule, X forward.
- `clips`: `loop`, `frames` (length the ability expects), `from_idle`, `to_idle`, `floor` (lowest allowed z), `jump` (cm a frame).
- `textures.normal`: `directx` when green points down (what the finish writes), `opengl` for a Blender bake.
- `material.hair_tint`: makes `MI_<name>_Hair` for slots with "Hair" in their name.
- `blueprint`: `parent` (C++ class) or `copy` (blueprint); `look` is the text of the `Look` struct with one accent part on a bone.
- `anim_blueprint`: `copy`, old -> new clip names, old -> new spring bones.
