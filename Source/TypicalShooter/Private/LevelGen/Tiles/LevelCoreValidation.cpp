#include "LevelGen/Tiles/LevelCoreValidation.h"

#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"

namespace LevelCoreValidationPrivate
{
	void Add(TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity, FString Message)
	{
		Issues.Add({Severity, MoveTemp(Message)});
	}

	void CheckFootprint(const ULevelCoreTile& Core, TArray<FLevelTileIssue>& Issues)
	{
		if (Core.Footprint.IsEmpty())
		{
			return;
		}
		if (!Core.Footprint.Contains(FHhAxialCoord(0, 0)))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("The footprint leaves out its anchor (0, 0), the cell of the prefab's origin."));
		}
		const TArray<FLevelCell> Cells = Core.GetCells(FLevelCell(0, 0, 0), 0);
		if (Cells.Num() < Core.Footprint.Num())
		{
			Add(Issues, ELevelTileIssueSeverity::Warning, TEXT("The footprint lists a cell more than once."));
		}
		if (!LevelRoomShapes::IsConnected(Cells))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("The footprint's cells are not connected: it fits no room."));
		}
	}

	void CheckKindsAndStyles(const ULevelCoreTile& Core, TArray<FLevelTileIssue>& Issues)
	{
		for (const ELevelRoomKind Kind : {ELevelRoomKind::Corridor, ELevelRoomKind::Entrance, ELevelRoomKind::MainExit, ELevelRoomKind::BonusElevator})
		{
			if (Core.RoomKinds.Contains(Kind))
			{
				Add(Issues, ELevelTileIssueSeverity::Warning, TEXT("Cores never stand in corridors or elevator shafts: those room kinds are ignored."));
				break;
			}
		}
		if (Core.Styles.ContainsByPredicate([](const FLevelCoreStyle& Entry) { return !Entry.Style || Entry.Weight <= 0.f; }))
		{
			Add(Issues, ELevelTileIssueSeverity::Warning, TEXT("A style entry is empty or has no weight: it is never picked."));
		}
	}

	bool NeedsReward(const ULevelCoreTile& Core)
	{
		return Core.RoomKinds.Contains(ELevelRoomKind::Shop) || Core.RoomKinds.Contains(ELevelRoomKind::Secret);
	}

	void CheckPoints(const ULevelCoreTile& Core, const FLevelTilePoints& Points, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		if (NeedsReward(Core) && Points.Rewards.IsEmpty())
		{
			Add(Issues, ELevelTileIssueSeverity::Error, TEXT("A shop / reward room core needs a reward point: offers and rewards stand there."));
		}
		const FBox Envelope = LevelTileEnvelope::GetCore(Core, Geometry);
		auto CheckInside = [&](const TArray<FTransform>& List, const TCHAR* What)
		{
			for (int32 Index = 0; Index < List.Num(); ++Index)
			{
				if (!Envelope.IsInsideOrOn(List[Index].GetLocation()))
				{
					Add(Issues, ELevelTileIssueSeverity::Error, FString::Printf(TEXT("%s point %d at %s is out of the footprint's space."),
						What, Index, *List[Index].GetLocation().ToCompactString()));
				}
			}
		};
		CheckInside(Points.Rewards, TEXT("Reward"));
		CheckInside(Points.Spawns, TEXT("Spawn"));
	}
}

TArray<FLevelTileIssue> LevelCoreValidation::Check(const ULevelTile& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry)
{
	using namespace LevelCoreValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	const ULevelCoreTile* Core = Cast<ULevelCoreTile>(&Tile);
	if (!Core)
	{
		Add(Issues, ELevelTileIssueSeverity::Error, TEXT("The Core role needs a Level Core Tile asset (footprint, styles); this tile is never placed."));
		return Issues;
	}
	CheckFootprint(*Core, Issues);
	CheckKindsAndStyles(*Core, Issues);
	if (Measure)
	{
		CheckPoints(*Core, Measure->Points, Geometry, Issues);
	}
	return Issues;
}
