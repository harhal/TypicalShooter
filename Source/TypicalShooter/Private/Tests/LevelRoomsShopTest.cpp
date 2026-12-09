// Tests for the shop room in the plan (LevelStructures R8): exactly one per level, a 1-2 cell dead end behind one unlocked
// door to a corridor, in the asked zone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsShopTest
{
	TArray<int32> FindShops(const FLevelRoomLayout& Layout)
	{
		TArray<int32> Shops;
		for (int32 Block = 0; Block < Layout.Blocks.Num(); ++Block)
		{
			if (Layout.Blocks[Block].Kind == ELevelRoomKind::Shop)
			{
				Shops.Add(Block);
			}
		}
		return Shops;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShopTest, "TypicalShooter.LevelRooms.Shop", LevelRoomsTest::Flags)
bool FLevelRoomsShopTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsShopTest;
	const FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	FLevelRoomsParams InZone = Params;
	InZone.ShopZone = 1;
	int32 Generated = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!TestTrue(FString::Printf(TEXT("Seed %d: generates"), Seed), LevelRooms::Generate(Params, Seed, 10, Layout)))
		{
			continue;
		}
		++Generated;
		const TArray<int32> Shops = FindShops(Layout);
		if (!TestEqual(FString::Printf(TEXT("Seed %d: one shop"), Seed), Shops.Num(), 1))
		{
			continue;
		}
		const int32 Shop = Shops[0];
		const FString Where = FString::Printf(TEXT("Seed %d, shop %d"), Seed, Shop);
		const int32 Size = Layout.Blocks[Shop].Cells.Num();
		TestTrue(Where + TEXT(": 1-2 cells"), Size >= Params.ShopSize.Min && Size <= Params.ShopSize.Max);
		const TArray<int32> Doors = Layout.GetDoorsOf(Shop);
		if (TestEqual(Where + TEXT(": a dead end with one door"), Doors.Num(), 1))
		{
			const FLevelDoor& Door = Layout.Doors[Doors[0]];
			TestTrue(Where + TEXT(": to a corridor"), Layout.Blocks[Door.GetOtherBlock(Shop)].IsCorridor());
			TestEqual(Where + TEXT(": unlocked"), Door.State, ELevelDoorState::Unlocked);
			TestEqual(Where + TEXT(": in its corridor's zone"), Layout.Blocks[Shop].Zone, Layout.Blocks[Door.GetOtherBlock(Shop)].Zone);
		}

		FLevelRoomLayout Zoned;
		if (LevelRooms::Generate(InZone, Seed, 10, Zoned))
		{
			const TArray<int32> ZonedShops = FindShops(Zoned);
			TestTrue(FString::Printf(TEXT("Seed %d: the shop in zone 1"), Seed), ZonedShops.Num() == 1 && Zoned.Blocks[ZonedShops[0]].Zone == 1);
		}
	}
	TestTrue(TEXT("Most seeds generate"), Generated >= LevelRoomsTest::SeedCount * 3 / 4);
	return true;
}

#endif
