#include "LevelGen/Rooms/LevelRoomTemplates.h"

#include "Algo/AllOf.h"
#include "LevelGen/Rooms/LevelRoomDoorSpots.h"
#include "LevelGen/Tiles/LevelCoreFootprint.h"

namespace LevelRoomTemplatesImpl
{
	/** A way to put the template behind a door: the cell one enters by and the turn. */
	struct FEntry
	{
		int32 Cell = INDEX_NONE;
		int32 Steps = 0;
	};

	/** Every cell one can enter by in every turn, in random order. */
	TArray<FEntry> MakeEntries(const TArray<FLevelTileCell>& Cells, FRandomStream& Random)
	{
		TArray<FEntry> Entries;
		for (int32 Cell = 0; Cell < Cells.Num(); ++Cell)
		{
			for (int32 Steps = 0; Steps < HexFaces::Num && !LevelTileCells::IsBlocking(Cells[Cell].Role); ++Steps)
			{
				Entries.Add({Cell, Steps});
			}
		}
		for (int32 Index = Entries.Num() - 1; Index > 0; --Index)
		{
			Entries.Swap(Index, Random.RandRange(0, Index));
		}
		return Entries;
	}

	/** Where the anchor of the template is when its entry cell lies on Target. */
	FLevelCell FindAnchor(const TArray<FLevelTileCell>& Cells, const FEntry& Entry, const FLevelCell& Target)
	{
		const FHhAxialCoord Offset = LevelCoreFootprint::Rotate(Cells[Entry.Cell].Offset, Entry.Steps);
		return FLevelCell(Target.Hex.CellCoord.X - Offset.CellCoord.X, Target.Hex.CellCoord.Y - Offset.CellCoord.Y, Target.Layer);
	}
}

int32 LevelRooms::AddTemplateBlock(FLevelRoomLayout& Layout, const ELevelRoomKind Kind, const TArray<FLevelTileCell>& Cells, const int32 Zone,
	const FLevelBlockCore& Core)
{
	TArray<FLevelCell> Taken;
	TArray<FLevelCell> Blocking;
	for (const FLevelPlacedTileCell& Cell : LevelTileCells::Place(Cells, Core.Anchor, Core.Steps))
	{
		Taken.Add(Cell.Cell);
		if (LevelTileCells::IsBlocking(Cell.Role))
		{
			Blocking.Add(Cell.Cell);
		}
	}
	const int32 Block = Layout.AddBlock(Kind, Taken, Zone);
	Layout.Blocks[Block].Blocking = MoveTemp(Blocking);
	Layout.Blocks[Block].Core = Core;
	return Block;
}

int32 LevelRooms::AttachTemplate(FLevelRoomLayout& Layout, const int32 Anchor, const FLevelTemplateRequest& Request, FRandomStream& Random)
{
	using namespace LevelRoomTemplatesImpl;
	const TArray<FEntry> Entries = MakeEntries(Request.Cells, Random);
	for (const FLevelDoorSpot& Spot : FindDoorSpots(Layout, Anchor, ELevelAttachDirs::Faces, Random))
	{
		const FLevelCell Target = LevelCells::GetNeighbor(Spot.Cell, Spot.Dir);
		for (const FEntry& Entry : Entries)
		{
			const FLevelBlockCore Core{Request.Entry, FindAnchor(Request.Cells, Entry, Target), Entry.Steps};
			if (!Algo::AllOf(LevelTileCells::Place(Request.Cells, Core.Anchor, Core.Steps),
				[&Layout](const FLevelPlacedTileCell& Cell) { return Layout.IsFree(Cell.Cell); }))
			{
				continue;
			}
			const int32 Block = AddTemplateBlock(Layout, Request.Kind, Request.Cells, Request.Zone, Core);
			if (AddDoor(Layout, Spot.Cell, Spot.Dir, Request.Door) != INDEX_NONE)
			{
				return Block;
			}
			Layout.RemoveLastBlock();
		}
	}
	return INDEX_NONE;
}
