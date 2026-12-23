#include "LevelGen/Tiles/LevelCoreValidation.h"

#include "Content/ProblemText.h"
#include "LevelGen/Rooms/LevelRoomCores.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelCoreValidationPrivate
{
	void Add(TArray<FLevelTileIssue>& Issues, const ELevelTileIssueSeverity Severity, FString Message)
	{
		Issues.Add({Severity, MoveTemp(Message)});
	}

	void CheckFootprint(const ULevelCoreTile& Core, TArray<FLevelTileIssue>& Issues)
	{
		const TArray<FHhAxialCoord> Offsets = LevelTileCells::GetOffsets(Core.Cells);
		if (Offsets.IsEmpty())
		{
			return;
		}
		if (!Offsets.Contains(FHhAxialCoord(0, 0)))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The footprint leaves out its anchor (0, 0), the cell of the prefab's origin.")));
		}
		const TArray<FLevelCell> Cells = Core.GetCells(FLevelCell(0, 0, 0), 0);
		if (Cells.Num() < Offsets.Num())
		{
			Add(Issues, ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("The footprint lists a cell more than once.")));
		}
		if (!LevelRoomShapes::IsConnected(Cells))
		{
			Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The footprint's cells are not connected: it fits no room.")));
		}
	}

	/** The role of the core's cell under Local (a location in the prefab's frame); unset outside its cells. */
	TOptional<ELevelTileCellRole> GetRoleAt(const ULevelCoreTile& Core, const FVector& Local, const FLevelRoomGeometry& Geometry)
	{
		const FHhAxialCoord Offset = LevelCoreFootprint::FindOffset(Local, Geometry);
		if (Core.Cells.IsEmpty())
		{
			return Offset == FHhAxialCoord(0, 0) ? TOptional<ELevelTileCellRole>(ELevelTileCellRole::Solid) : TOptional<ELevelTileCellRole>();
		}
		const FLevelTileCell* Cell = Core.Cells.FindByPredicate([&Offset](const FLevelTileCell& Each) { return Each.Offset == Offset; });
		return Cell ? TOptional<ELevelTileCellRole>(Cell->Role) : TOptional<ELevelTileCellRole>();
	}

	FString Describe(const FHhAxialCoord& Offset)
	{
		return PROBLEM_TEXT(TEXT("(%d, %d)"), Offset.CellCoord.X, Offset.CellCoord.Y);
	}

	/** A SpawnPoint / RewardPoint cell needs a point of its kind; a point on a Free cell may end up under another tile (CoreEditor R3). */
	void CheckPointCells(const ULevelCoreTile& Core, const TArray<FTransform>& Points, const ELevelTileCellRole Role, const FString& What,
		const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		for (const FLevelTileCell& Cell : Core.Cells)
		{
			if (Cell.Role == Role && !Points.ContainsByPredicate([&](const FTransform& Point) { return LevelCoreFootprint::FindOffset(Point.GetLocation(), Geometry) == Cell.Offset; }))
			{
				Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Cell %s is marked %s but the prefab has no %s point there."),
					*Describe(Cell.Offset), *UEnum::GetDisplayValueAsText(Role).ToString(), *What));
			}
		}
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			if (GetRoleAt(Core, Points[Index].GetLocation(), Geometry) == ELevelTileCellRole::Free)
			{
				Add(Issues, ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("%s point %d stands on a Free cell: another tile may take it."), *What, Index));
			}
		}
	}

	/** Slots stand on the core's cells (CoreEditor R3, R3a): outside them an error, on a Free cell a warning. */
	void CheckSlotCells(const ULevelCoreTile& Core, const TArray<FLevelTileSlot>& Slots, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			const FVector Location = Slots[Index].Transform.GetLocation();
			const TOptional<ELevelTileCellRole> Role = GetRoleAt(Core, Location, Geometry);
			if (!Role.IsSet())
			{
				Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Slot %d stands over cell %s, which is not the core's."),
					Index, *Describe(LevelCoreFootprint::FindOffset(Location, Geometry))));
			}
			else if (*Role == ELevelTileCellRole::Free)
			{
				Add(Issues, ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("Slot %d stands on a Free cell: another tile may take it."), Index));
			}
		}
	}

	void CheckPoints(const ULevelCoreTile& Core, const FLevelTilePoints& Points, const FLevelRoomGeometry& Geometry, TArray<FLevelTileIssue>& Issues)
	{
		const FBox Envelope = LevelTileEnvelope::GetCore(Core, Geometry);
		auto CheckInside = [&](const TArray<FTransform>& List, const FString& What)
		{
			for (int32 Index = 0; Index < List.Num(); ++Index)
			{
				if (!Envelope.IsInsideOrOn(List[Index].GetLocation()))
				{
					Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s point %d at %s is out of the footprint's space."),
						*What, Index, *List[Index].GetLocation().ToCompactString()));
				}
			}
		};
		CheckInside(Points.Rewards, PROBLEM_TEXT(TEXT("Reward")));
		CheckInside(Points.Spawns, PROBLEM_TEXT(TEXT("Spawn")));
	}
}

TArray<FLevelTileIssue> LevelCoreValidation::Check(const ULevelTile& Tile, const FLevelTileMeasure* Measure, const FLevelRoomGeometry& Geometry)
{
	using namespace LevelCoreValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	const ULevelCoreTile* Core = Cast<ULevelCoreTile>(&Tile);
	if (!Core)
	{
		Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The Core role needs a Level Core Tile asset (footprint, styles); this tile is never placed.")));
		return Issues;
	}
	CheckFootprint(*Core, Issues);
	if (Measure)
	{
		CheckPoints(*Core, Measure->Points, Geometry, Issues);
		CheckPointCells(*Core, Measure->Points.Spawns, ELevelTileCellRole::SpawnPoint, PROBLEM_TEXT(TEXT("spawn")), Geometry, Issues);
		CheckPointCells(*Core, Measure->Points.Rewards, ELevelTileCellRole::RewardPoint, PROBLEM_TEXT(TEXT("reward")), Geometry, Issues);
		CheckSlotCells(*Core, Measure->Slots, Geometry, Issues);
	}
	return Issues;
}

TArray<FLevelTileIssue> LevelCoreValidation::CheckRewardCores(const ULevelTileSet& Set)
{
	TArray<FLevelTileIssue> Issues;
	const FLevelTileSetRole* Role = Set.FindRole(ELevelTileRole::Core);
	for (const FLevelTileSetEntry& Entry : Role ? Role->Entries : TArray<FLevelTileSetEntry>())
	{
		const ULevelCoreTile* Core = Cast<ULevelCoreTile>(Entry.Tile);
		if (Core && LevelTilePoints::Collect(Core->Prefab.LoadSynchronous()).Rewards.IsEmpty())
		{
			LevelCoreValidationPrivate::Add(Issues, ELevelTileIssueSeverity::Error, PROBLEM_TEXT(
				TEXT("%s: a shop / reward room core needs a reward point: offers and rewards stand there."), *Core->GetName()));
		}
	}
	return Issues;
}
