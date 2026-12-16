// Tests for balconies and bridges over tall rooms (LevelStructures R12, R14): railing faces of upper rooms / corridors
// towards a tall room's air, corridor cells over a tall room, and the jump down never skipping a big arena.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"

namespace LevelRoomsOverlooksTest
{
	bool CanOverlook(const FLevelRoomLayout& Layout, const FLevelCell& Cell, const int32 Room)
	{
		const int32 Block = Layout.GetBlockAt(Cell);
		const FLevelBlock& From = Layout.Blocks[Block];
		return (From.IsCorridor() || From.Kind == ELevelRoomKind::Normal) && !Layout.IsStairCell(Cell)
			&& Layout.Blocks[Room].Zone <= From.Zone;
	}

	/** Blocks the free route reaches from the entrance, jumping down from overlooks too, never entering Excluded. */
	TSet<int32> ReachWithJumps(const FLevelRoomLayout& Layout, const int32 Excluded)
	{
		TSet<int32> Reached{Layout.Entrance};
		TArray<int32> Open{Layout.Entrance};
		auto Visit = [&](const int32 Block)
		{
			if (Block != Excluded && !Reached.Contains(Block))
			{
				Reached.Add(Block);
				Open.Add(Block);
			}
		};
		while (!Open.IsEmpty())
		{
			const int32 Block = Open.Pop();
			for (const int32 DoorId : Layout.GetDoorsOf(Block))
			{
				const FLevelDoor& Door = Layout.Doors[DoorId];
				if (LevelRoomGraph::IsFreePassage(Door))
				{
					Visit(Door.GetOtherBlock(Block));
				}
			}
			for (const FLevelOverlook& Overlook : Layout.Overlooks)
			{
				if (Layout.GetBlockAt(Overlook.Cell) == Block)
				{
					Visit(Overlook.Room);
				}
			}
		}
		return Reached;
	}

	void CheckOverlooks(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, int32& OutBridges)
	{
		for (const FLevelOverlook& Overlook : Layout.Overlooks)
		{
			const FString Where = FString::Printf(TEXT("Seed %d, overlook %s"), Layout.Seed, *Overlook.Cell.ToString());
			Test.TestFalse(Where + TEXT(": a horizontal face"), LevelCells::IsVertical(Overlook.Dir));
			Test.TestEqual(Where + TEXT(": faces its room's air"), Layout.GetAirBlockAt(LevelCells::GetNeighbor(Overlook.Cell, Overlook.Dir)), Overlook.Room);
			Test.TestTrue(Where + TEXT(": from a room / corridor, no stairs, not a later room"), CanOverlook(Layout, Overlook.Cell, Overlook.Room));
		}
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			for (const FLevelCell& Air : Layout.Blocks[Id].Air)
			{
				for (int32 Dir = 0; Dir < 6; ++Dir)
				{
					const FLevelCell Next = LevelCells::GetNeighbor(Air, LevelCells::FromIndex(Dir));
					if (Layout.GetBlockAt(Next) == INDEX_NONE || !CanOverlook(Layout, Next, Id))
					{
						continue;
					}
					const ELevelCellDir Back = LevelCells::FromIndex((Dir + 3) % 6);
					Test.TestTrue(FString::Printf(TEXT("Seed %d: every allowed face to the air is a railing"), Layout.Seed),
						Layout.Overlooks.ContainsByPredicate([&](const FLevelOverlook& Overlook) { return Overlook.Cell == Next && Overlook.Dir == Back; }));
				}
			}
			for (const FLevelCell& Cell : Layout.Blocks[Id].IsTall() ? Layout.Blocks[Id].Cells : TArray<FLevelCell>())
			{
				const int32 Over = Layout.GetBlockAt(LevelCells::GetNeighbor(Cell, ELevelCellDir::Up));
				if (Over != INDEX_NONE)
				{
					++OutBridges;
					Test.TestTrue(FString::Printf(TEXT("Seed %d: only corridors bridge a tall room"), Layout.Seed), Layout.Blocks[Over].IsCorridor());
				}
			}
		}
		for (const int32 Arena : Layout.BigArenas)
		{
			Test.TestFalse(FString::Printf(TEXT("Seed %d: jumping down never skips big arena %d (R14)"), Layout.Seed, Arena),
				ReachWithJumps(Layout, Arena).Contains(Layout.MainExit));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsOverlooksTest, "TypicalShooter.LevelRooms.Vertical.Overlooks", LevelRoomsTest::Flags)
bool FLevelRoomsOverlooksTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsOverlooksTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	LevelRoomsTest::SetHeights(Params, {ELevelRoomHeight::Tall});
	int32 Overlooks = 0;
	int32 CorridorOverlooks = 0;
	int32 Bridges = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			CheckOverlooks(*this, Layout, Bridges);
			Overlooks += Layout.Overlooks.Num();
			for (const FLevelOverlook& Overlook : Layout.Overlooks)
			{
				CorridorOverlooks += Layout.Blocks[Layout.GetBlockAt(Overlook.Cell)].IsCorridor() ? 1 : 0;
			}
		}
	}
	// No normal rooms (BiomeSettings R10): corridors are the only blocks that look down into a tall arena.
	TestEqual(TEXT("Every overlook is a corridor's"), CorridorOverlooks, Overlooks);
	TestTrue(TEXT("Some corridors overlook"), CorridorOverlooks > 0);
	TestTrue(TEXT("Some corridors bridge a tall room"), Bridges > 0);
	return true;
}

#endif
