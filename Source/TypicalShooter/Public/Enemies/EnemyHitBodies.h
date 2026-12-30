// Shots hit an enemy's body, not its movement capsule: the colliders of the mesh's physics asset follow the bones and take
// projectiles and aim traces (Docs/Features/Enemies.md, "Коллайдеры на костях"). An enemy without a skinned body keeps
// taking them with the capsule.

#pragma once

#include "CoreMinimal.h"

class ACharacter;

namespace EnemyHitBodies
{
	/** The character's mesh has colliders on its bones, or it has body parts (UEnemyBodyPartComponent). */
	TYPICALSHOOTER_API bool Has(const ACharacter& Character);

	/** On every machine, once the mesh is set: the bone colliders and the parts take shots and sight, the capsule only moves. */
	TYPICALSHOOTER_API void Apply(ACharacter& Character);

	/** Every machine: the dead body stops no more shots, but for the parts that say otherwise; a ragdoll keeps its own collision. */
	TYPICALSHOOTER_API void Disable(ACharacter& Character);
}
