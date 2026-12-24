// Doors as the game has them (the grey prefab: behaviour in its blueprint) for tests, and whether one lets a pawn through.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelDoor.h"

namespace LevelDoorTest
{
	inline ALevelDoor* Spawn(UWorld& World, const ELevelDoorState Role, const FTransform& At = FTransform::Identity, UClass* Prefab = nullptr)
	{
		UClass* Class = Prefab ? Prefab : TileTestContent::GetPrefab(ELevelTileRole::Door);
		ALevelDoor* Door = World.SpawnActorDeferred<ALevelDoor>(Class, At);
		Door->SetState(Role);
		Door->FinishSpawning(At);
		return Door;
	}

	/** Nothing of a pawn's width gets through the doorway, wherever it tries. */
	inline bool Blocks(const ALevelDoor& Door)
	{
		int32 Stopped = 0;
		const TArray<double> Sides = {-60.0, 0.0, 60.0};
		for (const double Side : Sides)
		{
			FHitResult Hit;
			const FTransform& At = Door.GetActorTransform();
			Stopped += Door.GetWorld()->SweepSingleByObjectType(Hit, At.TransformPosition(FVector(100.0, Side, 100.0)),
				At.TransformPosition(FVector(-100.0, Side, 100.0)), FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(30.f)) ? 1 : 0;
		}
		return Stopped == Sides.Num();
	}
}

#endif
