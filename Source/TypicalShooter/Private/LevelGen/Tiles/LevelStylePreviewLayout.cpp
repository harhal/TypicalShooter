// The fixed mini layout a style preview builds (LevelTiles R8).

#include "LevelGen/Tiles/LevelStylePreviewLayout.h"

namespace LevelStylePreviewLayoutPrivate
{
	ELevelCellDir Towards(const FLevelCell& From, const FLevelCell& To)
	{
		ELevelCellDir Dir = ELevelCellDir::Right;
		ensure(LevelCells::DirTowards(From, To, Dir));
		return Dir;
	}

	void Join(FLevelRoomLayout& Layout, const FLevelCell& From, const FLevelCell& To, const ELevelDoorState State)
	{
		ensure(LevelRooms::AddDoor(Layout, From, Towards(From, To), State) != INDEX_NONE);
	}
}

FLevelRoomLayout LevelStylePreviewLayout::Make()
{
	using namespace LevelStylePreviewLayoutPrivate;
	FLevelRoomLayout Layout;
	Layout.Space.Radius = 4;
	Layout.Space.LayerCount = 2;
	// A two cell arena, a corridor to the right ending in stairs up, the corridor going on above.
	Layout.AddBlock(ELevelRoomKind::SmallArena, {FLevelCell(0, 0, 0), FLevelCell(1, 0, 0)}, 0);
	Layout.AddBlock(ELevelRoomKind::Corridor, {FLevelCell(2, 0, 0), FLevelCell(3, 0, 0)}, 0);
	Layout.AddBlock(ELevelRoomKind::Corridor, {FLevelCell(3, 0, 1), FLevelCell(4, 0, 1)}, 0);
	Join(Layout, FLevelCell(1, 0, 0), FLevelCell(2, 0, 0), ELevelDoorState::Unlocked);
	Join(Layout, FLevelCell(3, 0, 0), FLevelCell(3, 0, 1), ELevelDoorState::Open);
	// A tall arena under the upper corridor's end, a railing over it.
	const int32 Tall = Layout.AddBlock(ELevelRoomKind::BigArena, {FLevelCell(4, -1, 0)}, 0);
	Layout.AddAir(Tall, {FLevelCell(4, -1, 1)});
	Layout.Overlooks.Add({FLevelCell(4, 0, 1), Towards(FLevelCell(4, 0, 1), FLevelCell(4, -1, 1)), Tall});
	// An arena below the corridor, one cell grated.
	Layout.AddBlock(ELevelRoomKind::BigArena, {FLevelCell(1, 1, 0), FLevelCell(2, 1, 0), FLevelCell(1, 2, 0), FLevelCell(2, 2, 0)}, 0);
	Join(Layout, FLevelCell(2, 0, 0), FLevelCell(2, 1, 0), ELevelDoorState::Arena);
	Layout.Grates.Add(FLevelCell(2, 2, 0));
	return Layout;
}
