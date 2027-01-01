# Unreal

```bash
R="bash ue/run.sh <enemy.json> <folder of export>"
CONTENT="/Game/Developers/EnemyProbe/{}" $R import     # trial: same with abp, setup, check, shot
$R import; $R abp; $R setup; $R check; SHOTS="Idle:0:0,Mark:50:-40,Death:80:-40" $R shot
```

- Trial first: `Content/Developers` is ignored by git. Delete the trial folder when done, from the file system with Unreal closed.
- `import` stops before an asset that exists. Re-import of a changed enemy: `REPLACE=1`; it keeps skeleton, physics asset and
  post-process animation blueprint. `ONLY=clips REPLACE=1` for clips alone. After a change of colliders `REPLACE=1 import`, then
  `REPLACE=1 setup`; if the list of bones changed, `setup` stops and says to delete the old `PA_` file first.
- `abp` before `setup`, so that the blueprint finds the animation class.
- Check `git status` after every step: only this enemy's assets may have changed.

## What the scripts do not do (editor, skill `unreal-mcp`; close only the editor you opened)
1. **Construction Script** of the blueprint: `Set Leader Pose Component` for every part in `components`, leader = Mesh. A blueprint
   made with `copy` has it for the copied parts only.
2. **Animation blueprint.** Copy the closest one: `ABP_CoachAffirmator` or `ABP_HumanResources` for bodies with
   `UEnemyBodyStateComponent`. In the copy check the states in `Clips`, their transitions, that the number for `Death` in
   `OnStateChanged` is the length of the new clip, the bones that `Push` rocks, and that `bInstant` starts a state at its end. A body on
   `SK_Mannequin` keeps the common animation blueprint and gets rocking from `HitLayer`
   (`EnemyHitReactions.md`); set only one of the two.
3. **Behaviour.** `Behavior` = `ST_Enemy_<Type>`, `Abilities` = `GA_Enemy_*`: "Настройка контента" in `EnemyBehaviorTrees.md`.
   Copy the closest tree. The wind-up in the ability and the clip must be equally long.
4. **C++** only for a new rule: child of `AEnemyCharacter` with `UEnemyBodyStateComponent` (`Docs/Technical/Api.md`, "Враги").
5. **Group**: add the type to the spawn tables of the run and the Balance lab, if the feature asks for it.

## Blueprint
Capsule sized to the body, mesh at minus half height, yaw -90; parts without collision; weak spots `Crosshair Only`; `Look` with one
accent part and `Tint Body Mesh` off; `Death Life Span` longer than the clip; ragdoll off when there is a death clip. `EmissiveStrength`
is 1: at 2 and more red turns orange.

## Tests
Register the type in `GetTypeNames()` (`Private/Tests/EnemyTypesTestContent.h`); that puts it under the common rules. Add
`TypicalShooter.Enemies.Types.<Type>Body.*` after `EnemiesTypesCasterBlueprintTest.cpp`: parts and LODs, colliders, the head is a weak
spot, states and clips, hits are told, replication, rocking, each ability and death (helpers in `EnemyBodyBlueprint.h`).

```bash
$R blueprints
$R tests "TypicalShooter.Enemies."          # HitBodies, WeakSpots, HitReactions, Types.Looks, Behavior.EveryEnemyHasTree
```

Then play it: `Lvl_FirstPerson`, shoot the head, an arm and through the cloth, break the attack, kill it in mid-air and at a wall,
as a client too.

## Traps
- The scripts use the legacy FBX import (console command `Interchange.FeatureFlags.Import.FBX 0`): their options exist only there.
- Material slots are set after the LODs, on copies of the array elements; edits in place are silently lost.
- A generated physics asset has 70 cm capsules, because the FBX skeleton has scale 100. The scripts set every shape themselves.
- A render needs about 150 s for shaders (`WARM`); grey or black means not enough. Hair with patches of the
  body's colours means that `material.hair_tint` is missing.
- The skeleton keeps old bones: after bones were removed or renamed, make the skeleton anew before anything refers to it.
- "Unable to build while Live Coding is active" is any open editor, also of another checkout.
