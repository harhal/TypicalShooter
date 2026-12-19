#include "LevelGen/Rooms/LevelCoreSlots.h"

#include "LevelGen/Tiles/LevelCoreFootprint.h"

FLevelCell LevelCoreSlots::GetCell(const FLevelTileSlot& Slot, const FLevelCell& Anchor, const int32 Rotation, const FLevelRoomGeometry& Geometry)
{
	const FHhAxialCoord Offset = LevelCoreFootprint::Rotate(LevelCoreFootprint::FindOffset(Slot.Transform.GetLocation(), Geometry), Rotation);
	return FLevelCell(Anchor.Hex.CellCoord.X + Offset.CellCoord.X, Anchor.Hex.CellCoord.Y + Offset.CellCoord.Y, Anchor.Layer);
}

TArray<FLevelCoreSlotCell> LevelCoreSlots::GroupByCell(const TArray<FLevelTileSlot>& Slots, const FLevelCell& Anchor, const int32 Rotation,
	const FLevelRoomGeometry& Geometry)
{
	TArray<FLevelCoreSlotCell> Groups;
	for (const FLevelTileSlot& Slot : Slots)
	{
		const FLevelCell Cell = GetCell(Slot, Anchor, Rotation, Geometry);
		FLevelCoreSlotCell* Group = Groups.FindByPredicate([&Cell](const FLevelCoreSlotCell& Each) { return Each.Cell == Cell; });
		(Group ? *Group : Groups.Add_GetRef({Cell})).Slots.Add(Slot);
	}
	return Groups;
}
