// Checks of level tiles (LevelTiles R6).

#include "LevelGen/Tiles/LevelTileValidation.h"

#include "Content/ProblemText.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelCoreValidation.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelStructureValidation.h"
#include "LevelGen/Tiles/LevelStationValidation.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelTileValidationPrivate
{
	void Add(TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity, FString Message)
	{
		Issues.Add({Severity, MoveTemp(Message)});
	}

	bool IsWalkableRole(const ELevelTileRole Role)
	{
		return Role == ELevelTileRole::Floor || Role == ELevelTileRole::Elevator || Role == ELevelTileRole::ElevatorCab;
	}

	void CheckSlots(const ALevelTileActor& Tile, const FLevelTileMeasure& Measure, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		if (Measure.Slots.IsEmpty())
		{
			return;
		}
		const FBox Envelope = LevelTileEnvelope::GetFor(Tile, Geometry);
		for (int32 Index = 0; Index < Measure.Slots.Num(); ++Index)
		{
			const FLevelTileSlot& Slot = Measure.Slots[Index];
			if (Slot.Kinds == 0)
			{
				Add(Issues, ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("Slot %d takes no kind of slot objects."), Index));
			}
			LevelStationValidation::CheckSlot(Tile, Slot, Issues);
			if (!Envelope.IsInsideOrOn(Slot.Transform.GetLocation()))
			{
				Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Slot %d at %s is out of the role's space %s - %s."), Index,
					*Slot.Transform.GetLocation().ToCompactString(), *Envelope.Min.ToCompactString(), *Envelope.Max.ToCompactString()));
			}
		}
	}

	/** A point tile without its point is never of use (LevelGenerationRules B4a). */
	void CheckPointTile(const ALevelTileActor& Tile, const FLevelTileMeasure& Measure, TArray<FLevelTileIssue>& Issues)
	{
		if (Tile.TileRole == ELevelTileRole::SpawnPoint && Measure.Points.Spawns.IsEmpty())
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("A spawn point tile needs a spawn point component: enemies appear there.")));
		}
		if (Tile.TileRole == ELevelTileRole::RewardPoint && Measure.Points.Rewards.IsEmpty())
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("A reward point tile needs a reward point component: the reward stands there.")));
		}
	}

	/** The actor the builder drives for the role (a door, a cab, cover...), else a static piece with bounds and a context. */
	void CheckTileClass(const ALevelTileActor& Tile, TArray<FLevelTileIssue>& Issues)
	{
		const UClass* Required = LevelTiles::GetPrefabClass(Tile.TileRole);
		if (!Tile.IsA(Required))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The tile must be an A%s (role %s): this one is not used."),
				*Required->GetName(), *StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Tile.TileRole))));
		}
	}

	void CheckGeometry(const ALevelTileActor& Tile, const FLevelTileMeasure& Measure, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		if (!Measure.Bounds.IsValid)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The prefab has no visible geometry.")));
			return;
		}
		const FBox Envelope = LevelTileEnvelope::GetFor(Tile, Geometry);
		if (!Envelope.IsInside(Measure.Bounds))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Geometry %s - %s is out of the role's space %s - %s: check the pivot and the scale."),
				*Measure.Bounds.Min.ToCompactString(), *Measure.Bounds.Max.ToCompactString(), *Envelope.Min.ToCompactString(), *Envelope.Max.ToCompactString()));
		}
		const bool bFloor = Tile.TileRole == ELevelTileRole::Floor;
		if (bFloor && FMath::Abs(Measure.Bounds.Max.Z) > ULevelGenSettings::Get().FloorTopTolerance)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The floor's top is at Z = %.0f; it must be at the origin (Z = 0)."), Measure.Bounds.Max.Z));
		}
		if (IsWalkableRole(Tile.TileRole) && !Measure.bBlocksPawn)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Nothing in the prefab blocks pawns: players fall through.")));
		}
		if (Tile.TileRole == ELevelTileRole::Door && !Measure.bThemedPartBlocksPawn)
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The door has no frame: the wall around the opening must stand under its Frame component.")));
		}
	}
}

TArray<FLevelTileIssue> LevelTileValidation::Check(const ALevelTileActor& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry)
{
	using namespace LevelTileValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	CheckTileClass(Tile, Issues);
	if (const ALevelStructureTileActor* Structure = Cast<ALevelStructureTileActor>(&Tile))
	{
		// A structure is its parts' prefabs.
		Issues.Append(LevelStructureValidation::Check(*Structure));
		return Issues;
	}
	if (const ALevelCoreTileActor* Core = Cast<ALevelCoreTileActor>(&Tile))
	{
		Issues.Append(LevelCoreValidation::Check(*Core, Measure, Geometry));
	}
	if (Measure)
	{
		CheckGeometry(Tile, *Measure, Geometry, Issues);
		CheckSlots(Tile, *Measure, Geometry, Issues);
		CheckPointTile(Tile, *Measure, Issues);
	}
	return Issues;
}

TArray<FLevelTileIssue> LevelTileValidation::CheckInWorld(UWorld& World, const TSubclassOf<ALevelTileActor> TileClass, const FLevelRoomGeometry& Geometry)
{
	if (!TileClass)
	{
		return {{ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("No tile."))}};
	}
	const FLevelTileMeasure Measure = LevelTileMeasure::Measure(World, *TileClass.Get());
	return Check(*GetDefault<ALevelTileActor>(TileClass), &Measure, Geometry);
}
