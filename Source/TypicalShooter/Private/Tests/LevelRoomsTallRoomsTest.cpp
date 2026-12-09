// Tests for tall rooms (LevelStructures R11): normal rooms and big arenas two layers high, the cells above them their air.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsTallRoomsTest
{
	FLevelCell Above(const FLevelCell& Cell)
	{
		return LevelCells::GetNeighbor(Cell, ELevelCellDir::Up);
	}

	/** A corridor cell over Block that may bridge it (LevelStructures R12): no stairs, not an earlier zone. */
	bool IsBridge(const FLevelRoomLayout& Layout, const FLevelBlock& Block, const FLevelCell& Cell)
	{
		const int32 Over = Layout.GetBlockAt(Cell);
		return Over != INDEX_NONE && Layout.Blocks[Over].IsCorridor() && !Layout.IsStairCell(Cell) && Layout.Blocks[Over].Zone >= Block.Zone;
	}

	bool CanBeTall(const FLevelRoomLayout& Layout, const FLevelBlock& Block)
	{
		int32 Free = 0;
		for (const FLevelCell& Cell : Block.Cells)
		{
			if (!Layout.Space.Contains(Above(Cell)) || (Layout.GetBlockAt(Above(Cell)) != INDEX_NONE && !IsBridge(Layout, Block, Above(Cell))))
			{
				return false;
			}
			Free += Layout.GetBlockAt(Above(Cell)) == INDEX_NONE ? 1 : 0;
		}
		return Free > 0 && (Block.Kind == ELevelRoomKind::Normal || Block.Kind == ELevelRoomKind::BigArena);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsTallRoomsTest, "TypicalShooter.LevelRooms.Vertical.TallRooms", LevelRoomsTest::Flags)
bool FLevelRoomsTallRoomsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsTallRoomsTest;
	FLevelRoomsParams Always = LevelRoomsTest::MakeParams();
	Always.TallRoomChance = 1.f;
	FLevelRoomsParams Never = Always;
	Never.TallRoomChance = 0.f;
	int32 TallRooms = 0;
	int32 TallArenas = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Always, Seed, 10, Layout))
		{
			continue;
		}
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			const FLevelBlock& Block = Layout.Blocks[Id];
			const FString Where = FString::Printf(TEXT("Seed %d, block %d"), Seed, Id);
			if (!Block.IsTall())
			{
				TestFalse(Where + TEXT(": with chance 1 every room that can be tall is"), CanBeTall(Layout, Block));
				continue;
			}
			TallRooms += Block.Kind == ELevelRoomKind::Normal ? 1 : 0;
			TallArenas += Block.Kind == ELevelRoomKind::BigArena ? 1 : 0;
			TestTrue(Where + TEXT(": a normal room or a big arena"), Block.Kind == ELevelRoomKind::Normal || Block.Kind == ELevelRoomKind::BigArena);
			for (const FLevelCell& Cell : Block.Cells)
			{
				const FLevelCell Air = Above(Cell);
				if (!Block.Air.Contains(Air))
				{
					TestTrue(Where + TEXT(": above every cell its air or a bridge"), IsBridge(Layout, Block, Air));
					continue;
				}
				TestEqual(Where + TEXT(": no block owns the air"), Layout.GetBlockAt(Air), int32(INDEX_NONE));
				TestEqual(Where + TEXT(": the air is the room's"), Layout.GetAirBlockAt(Air), Id);
				TestFalse(Where + TEXT(": the air is not free"), Layout.IsFree(Air));
				TestFalse(Where + TEXT(": no door in the air"), Layout.HasDoorAt(Air));
			}
		}
		FLevelRoomLayout Again;
		LevelRooms::Generate(Always, Seed, 10, Again);
		TestEqual(FString::Printf(TEXT("Seed %d: the same seed, the same tall rooms"), Seed),
			Again.Blocks.FilterByPredicate([](const FLevelBlock& Block) { return Block.IsTall(); }).Num(),
			Layout.Blocks.FilterByPredicate([](const FLevelBlock& Block) { return Block.IsTall(); }).Num());

		FLevelRoomLayout Flat;
		if (LevelRooms::Generate(Never, Seed, 10, Flat))
		{
			TestFalse(FString::Printf(TEXT("Seed %d: chance 0, no tall rooms"), Seed),
				Flat.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return Block.IsTall(); }));
		}
	}
	TestTrue(TEXT("Some rooms are tall"), TallRooms > 0);
	TestTrue(TEXT("Some big arenas are tall"), TallArenas > 0);
	return true;
}

#endif
