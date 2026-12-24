#include "LevelGen/Rooms/LevelRoomShop.h"

#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"

namespace LevelRoomShopImpl
{
	/** Corridors of Zone, or every corridor if Zone is -1 or has none; shuffled. */
	TArray<int32> GetAnchors(const FLevelRoomLayout& Layout, const int32 Zone, FRandomStream& Random)
	{
		TArray<int32> All;
		TArray<int32> InZone;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (Layout.Blocks[Block].IsCorridor())
			{
				All.Add(Block);
				if (Layout.Blocks[Block].Zone == Zone)
				{
					InZone.Add(Block);
				}
			}
		}
		TArray<int32> Anchors = InZone.IsEmpty() ? All : InZone;
		for (int32 Index = Anchors.Num() - 1; Index > 0; --Index)
		{
			Anchors.Swap(Index, Random.RandRange(0, Index));
		}
		return Anchors;
	}
}

namespace LevelRooms
{
	bool PlaceShop(FLevelRoomLayout& Layout, const FLevelRoomsParams& Params)
	{
		FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomShop);
		for (const int32 Anchor : LevelRoomShopImpl::GetAnchors(Layout, Params.ShopZone, Random))
		{
			const int32 Shop = AttachBlock(Layout, Anchor, ELevelRoomKind::Shop, Params.ShopSize.Min, Params.ShopSize.Roll(Random),
				Layout.Blocks[Anchor].Zone, ELevelDoorState::Unlocked, ELevelAttachDirs::Faces, Random);
			if (Shop != INDEX_NONE)
			{
				return true;
			}
		}
		return false;
	}
}
