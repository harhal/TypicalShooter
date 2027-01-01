// How a robot that fell apart is told from a whole one, for the tests of death.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyCharacter.h"

namespace EnemiesDeathPartsTest
{
	/** A second body is seen in the place of the whole one. A weapon hangs on a hand of either and is not a body. */
	inline bool ShowsParts(const AEnemyCharacter& Enemy)
	{
		for (const USkeletalMeshComponent* Mesh : TInlineComponentArray<USkeletalMeshComponent*>(&Enemy))
		{
			if (Mesh != Enemy.GetMesh() && Mesh->GetAttachParent() == Enemy.GetMesh()->GetAttachParent() && Mesh->GetSkeletalMeshAsset() && Mesh->IsVisible() && !Mesh->bHiddenInGame)
			{
				return true;
			}
		}
		return false;
	}
}

#endif
