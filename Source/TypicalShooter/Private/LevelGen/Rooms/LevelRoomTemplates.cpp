#include "LevelGen/Rooms/LevelRoomTemplates.h"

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
