// Checks of level tiles (LevelTiles R6).

#include "LevelGen/Tiles/LevelTileValidation.h"

#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelGen/Tiles/LevelCoreValidation.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelTileValidationPrivate
{
	/** How far a floor's top may be off the origin, cm. */
	constexpr double FloorTopTolerance = 5.0;

	void Add(TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity, FString Message)
	{
		Issues.Add({Severity, MoveTemp(Message)});
	}

	bool IsWalkableRole(const ELevelTileRole Role)
	{
		return Role == ELevelTileRole::Floor || Role == ELevelTileRole::Elevator || Role == ELevelTileRole::Lift || Role == ELevelTileRole::ElevatorCab;
	}

	void CheckSlots(const ULevelTile& Tile, const FLevelTileMeasure& Measure, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		if (Measure.Slots.IsEmpty())
		{
			return;
		}
		const int32 TriggerKinds = (1 << static_cast<int32>(EArenaTriggerKind::Target)) | (1 << static_cast<int32>(EArenaTriggerKind::Destructible))
			| (1 << static_cast<int32>(EArenaTriggerKind::Button));
		const FBox Envelope = LevelTileEnvelope::GetFor(Tile, Geometry);
		for (int32 Index = 0; Index < Measure.Slots.Num(); ++Index)
		{
			const FLevelTileTriggerSlot& Slot = Measure.Slots[Index];
			if ((Slot.Kinds & TriggerKinds) == 0)
			{
				Add(Issues, ELevelTileIssueSeverity::Warning, FString::Printf(TEXT("Trigger slot %d takes no target, button or destructible."), Index));
			}
			if (!Envelope.IsInsideOrOn(Slot.Transform.GetLocation()))
			{
				Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("Trigger slot %d at %s is out of the role's space %s - %s."), Index,
					*Slot.Transform.GetLocation().ToCompactString(), *Envelope.Min.ToCompactString(), *Envelope.Max.ToCompactString()));
			}
		}
	}

	/** A point tile without its point is never of use (LevelGenerationRules B4a). */
	void CheckPointTile(const ULevelTile& Tile, const FLevelTileMeasure& Measure, TArray<FLevelTileIssue>& Issues)
	{
		if (Tile.Role == ELevelTileRole::SpawnPoint && Measure.Points.Spawns.IsEmpty())
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("A spawn point tile needs a spawn point component: enemies appear there."));
		}
		if (Tile.Role == ELevelTileRole::RewardPoint && Measure.Points.Rewards.IsEmpty())
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("A reward point tile needs a reward point component: the reward stands there."));
		}
	}

	/** The actor the builder drives for the role (a door, a lift, cover...), else a static piece with bounds and a context. */
	void CheckPrefabClass(const ULevelTile& Tile, const UClass& Prefab, TArray<FLevelTileIssue>& Issues)
	{
		const UClass* Required = LevelTiles::GetPrefabClass(Tile.Role);
		if (!Prefab.IsChildOf(Required))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("The prefab must be an A%s (role %s): this one is not used."),
				*Required->GetName(), *StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Tile.Role))));
		}
	}

	void CheckGeometry(const ULevelTile& Tile, const FLevelTileMeasure& Measure, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		if (!Measure.Bounds.IsValid)
		{
			if (Tile.Role == ELevelTileRole::PuzzleLamps)
			{
				return; // its lamps appear with the puzzle: as many as it has triggers
			}
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("The prefab has no visible geometry."));
			return;
		}
		const FBox Envelope = LevelTileEnvelope::GetFor(Tile, Geometry);
		if (!Envelope.IsInside(Measure.Bounds))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("Geometry %s - %s is out of the role's space %s - %s: check the pivot and the scale."),
				*Measure.Bounds.Min.ToCompactString(), *Measure.Bounds.Max.ToCompactString(), *Envelope.Min.ToCompactString(), *Envelope.Max.ToCompactString()));
		}
		const bool bFloor = Tile.Role == ELevelTileRole::Floor;
		if (bFloor && FMath::Abs(Measure.Bounds.Max.Z) > FloorTopTolerance)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("The floor's top is at Z = %.0f; it must be at the origin (Z = 0)."), Measure.Bounds.Max.Z));
		}
		if (IsWalkableRole(Tile.Role) && !Measure.bBlocksPawn)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("Nothing in the prefab blocks pawns: players fall through."));
		}
	}
}

TArray<FLevelTileIssue> LevelTileValidation::Check(const ULevelTile& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry)
{
	using namespace LevelTileValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	if (Tile.Prefab.IsNull())
	{
		Add(Issues, ELevelTileIssueSeverity::Error, TEXT("No prefab."));
	}
	if (Tile.Role == ELevelTileRole::Core)
	{
		Issues.Append(LevelCoreValidation::Check(Tile, Measure, Geometry));
	}
	if (Tile.Role == ELevelTileRole::Exit)
	{
		if (const UClass* Prefab = Tile.Prefab.LoadSynchronous())
		{
			CheckPrefabClass(Tile, *Prefab, Issues);
		}
	}
	if (Measure)
	{
		CheckGeometry(Tile, *Measure, Geometry, Issues);
		CheckSlots(Tile, *Measure, Geometry, Issues);
		CheckPointTile(Tile, *Measure, Issues);
	}
	return Issues;
}

TArray<FLevelTileIssue> LevelTileValidation::CheckInWorld(UWorld& World, const ULevelTile& Tile, const FLevelRoomGeometry& Geometry)
{
	UClass* Prefab = Tile.Prefab.LoadSynchronous();
	if (!Prefab)
	{
		TArray<FLevelTileIssue> Issues = Check(Tile, nullptr, Geometry);
		if (!Tile.Prefab.IsNull())
		{
			LevelTileValidationPrivate::Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("Prefab %s does not load."), *Tile.Prefab.ToString()));
		}
		return Issues;
	}
	const FLevelTileMeasure Measure = LevelTileMeasure::Measure(World, *Prefab);
	TArray<FLevelTileIssue> Issues = Check(Tile, &Measure, Geometry);
	if (Tile.Role != ELevelTileRole::Exit) // Check has reported it
	{
		LevelTileValidationPrivate::CheckPrefabClass(Tile, *Prefab, Issues);
	}
	return Issues;
}
