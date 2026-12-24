// The mini layout a style preview builds (LevelTiles R8), from ULevelTilePreviewSettings.

#include "LevelGen/Tiles/LevelStylePreviewLayout.h"

#include "Algo/Transform.h"
#include "LevelGen/Tiles/LevelTilePreviewSettings.h"

namespace LevelStylePreviewLayoutPrivate
{
	ELevelCellDir Towards(const FLevelCell& From, const FLevelCell& To)
	{
		ELevelCellDir Dir = ELevelCellDir::Right;
		ensure(LevelCells::DirTowards(From, To, Dir));
		return Dir;
	}

	FLevelCell ToCell(const FIntVector& Cell)
	{
		return FLevelCell(Cell.X, Cell.Y, Cell.Z);
	}

	TArray<FLevelCell> ToCells(const TArray<FIntVector>& Cells)
	{
		TArray<FLevelCell> Result;
		Algo::Transform(Cells, Result, &ToCell);
		return Result;
	}
}

FLevelRoomLayout LevelStylePreviewLayout::Make()
{
	using namespace LevelStylePreviewLayoutPrivate;
	const ULevelTilePreviewSettings& Settings = ULevelTilePreviewSettings::Get();
	FLevelRoomLayout Layout;
	Layout.Space.Radius = Settings.LevelRadius;
	Layout.Space.LayerCount = Settings.LevelLayers;
	for (const FLevelPreviewBlock& Block : Settings.LevelBlocks)
	{
		const int32 Id = Layout.AddBlock(Block.Kind, ToCells(Block.Cells), 0);
		if (!Block.Air.IsEmpty())
		{
			Layout.AddAir(Id, ToCells(Block.Air));
		}
	}
	for (const FLevelPreviewDoor& Door : Settings.LevelDoors)
	{
		const FLevelCell From = ToCell(Door.From);
		ensure(LevelRooms::AddDoor(Layout, From, Towards(From, ToCell(Door.To)), Door.State) != INDEX_NONE);
	}
	for (const FLevelPreviewOverlook& Overlook : Settings.LevelOverlooks)
	{
		const FLevelCell Cell = ToCell(Overlook.Cell);
		const FLevelCell Over = ToCell(Overlook.Over);
		Layout.Overlooks.Add({Cell, Towards(Cell, Over), Layout.GetAirBlockAt(Over)});
	}
	Layout.Grates.Append(ToCells(Settings.LevelGrates));
	return Layout;
}
