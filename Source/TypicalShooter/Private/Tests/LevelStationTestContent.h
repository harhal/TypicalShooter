// A station in the chamfer of a style, as the level puts it together, and what has to be true of the two.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelStationValidation.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "Recycling/RecyclingStation.h"
#include "Tests/RunContentTestFixture.h"

namespace LevelStationTestContent
{
	inline TArray<UClass*> GetChamfers()
	{
		return RunContentTest::GetPrefabs(ELevelTileRole::ChamferCorner).FilterByPredicate([](UClass* Tile) { return LevelTiles::HoldsStation(TSoftClassPtr<ALevelTileActor>(Tile)); });
	}

	/** The side of a chamfer's wall towards the corridor, from its middle. */
	inline double GetWallFace() { return 21.0; }

	/** The chamfer at the origin, +X to the corridor, and the station in its slot. */
	struct FPlaced
	{
		ALevelTileActor* Chamfer = nullptr;
		ARecyclingStation* Station = nullptr;

		FBox GetBounds() const { return Station->CalculateComponentsBoundingBoxInLocalSpace(true).TransformBy(Station->GetActorTransform()); }

		double GetFront() const { return GetBounds().Max.X; }

		/** In the triangle behind a corner chamfer: 120 degrees between the cell's outer walls. */
		bool IsBehindWalls() const
		{
			const double Depth = ULevelGenSettings::Get().TileSize / UE_SQRT_3 / 2.0;
			const FBox Box = GetBounds();
			for (const double Side : {Box.Min.Y, Box.Max.Y})
			{
				if (Box.Min.X < FMath::Abs(Side) / UE_SQRT_3 - Depth)
				{
					return false;
				}
			}
			return Box.Min.Z > -1.0;
		}

		/** Nothing of the chamfer between where the robot turns round and the bay. */
		bool IsWayFree(const UWorld* World) const
		{
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(Station);
			const FVector Up(0.0, 0.0, 60.0);
			return !World->SweepTestByChannel(Station->GetApproach() + Up, Station->GetBayPlace().GetLocation() + Up, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(40.f), Params);
		}

		bool IsTraySeen(const UWorld* World) const
		{
			const AItemsContainer* Tray = Station->GetTray();
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(Tray);
			const FVector Eyes(150.0, Tray ? Tray->GetActorLocation().Y : 0.0, 150.0);
			return Tray && !World->LineTraceTestByChannel(Eyes, Tray->GetActorLocation(), ECC_Visibility, Params);
		}

		void Destroy() const
		{
			Station->Destroy();
			Chamfer->Destroy();
		}
	};

	inline FPlaced Place(UWorld& World, UClass* ChamferClass, UClass* StationClass)
	{
		FPlaced Placed;
		Placed.Chamfer = World.SpawnActor<ALevelTileActor>(ChamferClass, FTransform::Identity);
		const FLevelTileSlot* Slot = nullptr;
		const TArray<FLevelTileSlot> Slots = LevelSlots::Collect(ChamferClass);
		Slot = Slots.FindByPredicate([](const FLevelTileSlot& Each) { return Each.Accepts(ELevelSlotKind::Station); });
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Placed.Station = World.SpawnActor<ARecyclingStation>(StationClass, Slot->Transform, Params);
		return Placed;
	}
}

#endif
