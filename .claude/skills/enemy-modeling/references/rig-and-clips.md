# Rig and clips

## Rig
- Armature object `Armature`, origin, scale 1. All parts share it. Up to 4 bones a vertex, no vertex without a bone.
- No mesh object may be named like a bone: FBX then renames the bone.
- Bones that the game needs: `pelvis`, `spine_*`, `head`, limbs with `_l` / `_r`; a bone for each thing that opens, falls off, fires or
  carries a beam; chains for tail, tassels, long cloth.
- On `SK_Mannequin` keep the bones and their rest rotations as they are; move joints to the body, not the body to the joints.
- `Guide*` objects (the capsule) are never exported.
- Stress poses before going on: crouch, arms overhead, twist, stride. Skill `blender-character-rigging` for collapsing joints.

## Clips
`A_<Enemy>_<Clip>`, 30 fps, first frame 0, no root motion. Lengths come from the ability asset (`GA_Enemy_*`): read them there first,
write them into `frames`. The states are those of `UEnemyBodyStateComponent`.

| State | Clip | Ends |
|---|---|---|
| Calm | `Idle` loop, 3-4 s; a move loop (`Fly`, `Walk`); a stop if the body has inertia | loops close |
| Ability | wind-up that reads from across the room; the blow falls on the frame the ability fires | starts from Idle, last pose holds, no loop |
| AbilityDone | release, back to Idle | starts from the wind-up's hold, ends in Idle |
| AbilityBroken | interrupted: the pose snaps apart, the glow's focus is lost | the same |
| Stagger | longer than the stagger itself (0.8 s -> about 1.4 s), so the game never waits for a clip | from and to Idle |
| Death | shorter than `Death Life Span`; the last pose stays | from Idle. Or no clip and `Ragdoll On Death` |

- An ability with several moments (jump, flight, landing) gets a clip each: `ScavengerBody.md`, `BossCentaur.md`.
- On `SK_Mannequin` make only what the common clips do not have.
- Hanging things (tassels, cloth, tail) swing in the keys: a damped spring over the parent's motion, run twice through a loop so that
  its ends meet. The answer to hits is not keyed: the animation blueprint rocks the body.
- Which clip plays is decided in the animation blueprint, never in C++.
- `clips` measures the skinned mesh. A real snap may raise `jump` for that clip in the json; do not raise it to hide a pop. A floating
  body may dip its tassels at death: `floor`. Numbers do not show crossing cloth and broken wrists: look at the sheets.

## Colliders and weak spots
- 5 bodies or more. Capsules inside the silhouette on torso, head, arms, legs and big solid parts. None on horns, ears, hair, tail,
  cloth, tassels: a shot through a sleeve must not count. No shape as big as the body (the check fails at 0.75 of its half extent).
- Bodies follow bones, so put them on the bone that moves the part.
- Head: a `Head` weak spot of radius about 14 on bone `head`, its centre in the face, reaching out of the head capsule on every side the
  player sees. Any other vulnerable part (tank, antenna, reactor) is a `Core`; mark it with the type's glow, so the player sees
  where to aim. Kind and multiplier are set in the blueprint: multiplier 0 takes the project's value.
- A part with its own health or a shield is a `UEnemyBodyPartComponent`, not a weak spot.
- The accent part of `Look` is small, glows, sits on a bone, and lies on or just in front of the surface.
