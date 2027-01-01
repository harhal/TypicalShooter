// How a robot that fell apart is told from a whole one, for the tests of death.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/InstancedStaticMeshComponent.h"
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

	/** How much of the robot is burnt away where it is burnt least, head and weapon included, 0-1; 1 once nothing of it is seen, -1: a
	 *  seen part of it does not burn. */
	inline float PlatingBurnt(const AEnemyCharacter& Enemy)
	{
		float Least = 1.f;
		for (const UMeshComponent* Mesh : TInlineComponentArray<UMeshComponent*>(&Enemy))
		{
			const bool bFlames = Mesh->IsA<UInstancedStaticMeshComponent>();
			const bool bFireproof = Mesh->ComponentHasTag(TEXT("Fireproof")); // outlives the body by design
			if (Mesh == FindParts(Enemy) || bFlames || bFireproof || !Mesh->IsVisible() || Mesh->bHiddenInGame || !Mesh->GetMaterial(0))
			{
				continue;
			}
			float Burnt = -1.f;
			Least = FMath::Min(Least, Mesh->GetMaterial(0)->GetScalarParameterValue(FName(TEXT("Burn")), Burnt) ? Burnt : -1.f);
		}
		return Least;
	}

	/** Names of the pieces that fall each by itself: bones of the parts the whole body does not have. */
	inline TArray<FName> ListPieces(const AEnemyCharacter& Enemy)
	{
		TArray<FName> Pieces;
		const USkeletalMeshComponent* Parts = FindParts(Enemy);
		for (int32 Bone = 0; Parts && Bone < Parts->GetNumBones(); ++Bone)
		{
			if (Enemy.GetMesh()->GetBoneIndex(Parts->GetBoneName(Bone)) == INDEX_NONE)
			{
				Pieces.Add(Parts->GetBoneName(Bone));
			}
		}
		return Pieces;
	}

	/** Where the pieces are, in the world. */
	inline TArray<FVector> PlacesOfPieces(const AEnemyCharacter& Enemy)
	{
		TArray<FVector> Places;
		for (const FName Piece : ListPieces(Enemy))
		{
			Places.Add(FindParts(Enemy)->GetBoneLocation(Piece));
		}
		return Places;
	}

	/** Height of the highest piece over the place the robot stands on, cm. */
	inline double TopOfPieces(const AEnemyCharacter& Enemy)
	{
		double Top = 0.0;
		for (const FName Piece : ListPieces(Enemy))
		{
			Top = FMath::Max(Top, FindParts(Enemy)->GetBoneLocation(Piece).Z - Enemy.GetMesh()->GetComponentLocation().Z);
		}
		return Top;
	}
}

#endif
