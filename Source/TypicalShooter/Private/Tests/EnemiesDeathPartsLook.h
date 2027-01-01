// How a robot that fell apart is told from a whole one, for the tests of death.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Materials/MaterialInterface.h"

namespace EnemiesDeathPartsTest
{
	/** The second body that is seen in the place of the whole one, or null. A weapon hangs on a hand of either and is not a body. */
	inline const USkeletalMeshComponent* FindParts(const AEnemyCharacter& Enemy)
	{
		for (const USkeletalMeshComponent* Mesh : TInlineComponentArray<USkeletalMeshComponent*>(&Enemy))
		{
			if (Mesh != Enemy.GetMesh() && Mesh->GetAttachParent() == Enemy.GetMesh()->GetAttachParent() && Mesh->GetSkeletalMeshAsset() && Mesh->IsVisible() && !Mesh->bHiddenInGame)
			{
				return Mesh;
			}
		}
		return nullptr;
	}

	inline bool ShowsParts(const AEnemyCharacter& Enemy)
	{
		return FindParts(Enemy) != nullptr;
	}

	/** Seconds the cubes of a crumbling body have been falling for; -1: it is not made of cubes. */
	inline float FallOf(const AEnemyCharacter& Enemy)
	{
		const USkeletalMeshComponent* Parts = FindParts(Enemy);
		float Fall = -1.f;
		return Parts && Parts->GetMaterial(0) && Parts->GetMaterial(0)->GetScalarParameterValue(FName(TEXT("Fall")), Fall) ? Fall : -1.f;
	}
}

#endif
