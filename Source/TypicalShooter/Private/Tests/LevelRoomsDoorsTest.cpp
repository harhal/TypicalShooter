// Tests for the block layout: door rules and attaching blocks (LevelRooms R2-R5).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"

namespace LevelRoomsDoorsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomLayout MakeLayout()
	{
		FLevelRoomLayout Layout;
		Layout.Space.Radius = 4;
		Layout.Space.LayerCount = 3;
		return Layout;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorRulesTest, "TypicalShooter.LevelRooms.Doors.Rules", LevelRoomsDoorsTest::Flags)
bool FLevelRoomsDoorRulesTest::RunTest(const FString& Parameters)
{
	FLevelRoomLayout Layout = LevelRoomsDoorsTest::MakeLayout();
	const int32 RoomA = Layout.AddBlock(ELevelRoomKind::SmallArena, {FLevelCell(0, 0, 1)}, 0);
	const int32 RoomB = Layout.AddBlock(ELevelRoomKind::SmallArena, {FLevelCell(1, 0, 1)}, 0);
	const int32 Corridor = Layout.AddBlock(ELevelRoomKind::Corridor, {FLevelCell(0, 1, 1), FLevelCell(0, 2, 1)}, 0);
	const int32 Upper = Layout.AddBlock(ELevelRoomKind::Corridor, {FLevelCell(0, 1, 2)}, 0);
	const int32 UpperRoom = Layout.AddBlock(ELevelRoomKind::SmallArena, {FLevelCell(0, 0, 2)}, 0);

	TestEqual(TEXT("Room and room do not join"), LevelRooms::AddDoor(Layout, FLevelCell(0, 0, 1), ELevelCellDir::Right, ELevelDoorState::Open), INDEX_NONE);
	TestNotEqual(TEXT("A broken door may stand between them"), LevelRooms::AddDoor(Layout, FLevelCell(0, 0, 1), ELevelCellDir::Right, ELevelDoorState::Broken), int32(INDEX_NONE));
	TestEqual(TEXT("Only one broken door per pair"), LevelRooms::AddDoor(Layout, FLevelCell(1, 0, 1), ELevelCellDir::Left, ELevelDoorState::Broken), INDEX_NONE);
	TestTrue(TEXT("A broken door is no link"), Layout.GetLinkedBlocks(RoomA).IsEmpty());

	ELevelCellDir ToCorridor;
	LevelCells::DirTowards(FLevelCell(0, 0, 1), FLevelCell(0, 1, 1), ToCorridor);
	TestNotEqual(TEXT("Room joins corridor"), LevelRooms::AddDoor(Layout, FLevelCell(0, 0, 1), ToCorridor, ELevelDoorState::Open), int32(INDEX_NONE));
	TestEqual(TEXT("One door per pair"), LevelRooms::AddDoor(Layout, FLevelCell(0, 1, 1), LevelCells::Opposite(ToCorridor), ELevelDoorState::Unlocked), INDEX_NONE);
	TestEqual(TEXT("Room links the corridor"), Layout.GetLinkedBlocks(RoomA), TArray<int32>{Corridor});
	TestNotEqual(TEXT("Corridor joins the corridor above (stairs)"), LevelRooms::AddDoor(Layout, FLevelCell(0, 1, 1), ELevelCellDir::Up, ELevelDoorState::Open), int32(INDEX_NONE));
	TestEqual(TEXT("Room does not join the room above"), LevelRooms::AddDoor(Layout, FLevelCell(0, 0, 1), ELevelCellDir::Up, ELevelDoorState::Open), INDEX_NONE);
	ELevelCellDir Along;
	LevelCells::DirTowards(FLevelCell(0, 1, 1), FLevelCell(0, 2, 1), Along);
	TestEqual(TEXT("No door inside a block"), LevelRooms::AddDoor(Layout, FLevelCell(0, 1, 1), Along, ELevelDoorState::Open), INDEX_NONE);

	const int32 RewardRoom = Layout.AddBlock(ELevelRoomKind::RewardRoom, {FLevelCell(-1, 0, 1)}, 0);
	TestNotEqual(TEXT("A reward room joins a room"), LevelRooms::AddDoor(Layout, FLevelCell(-1, 0, 1), ELevelCellDir::Right, ELevelDoorState::RewardRoomWall), int32(INDEX_NONE));

	Layout.RemoveBlocks({RoomB});
	TestEqual(TEXT("Removing renumbers the blocks"), Layout.GetBlockAt(FLevelCell(0, 1, 1)), Corridor - 1);
	TestEqual(TEXT("Removing frees the cells"), Layout.GetBlockAt(FLevelCell(1, 0, 1)), INDEX_NONE);
	TestEqual(TEXT("Removing drops the doors"), Layout.Doors.Num(), 3);
	TestEqual(TEXT("Doors are renumbered"), Layout.GetLinkedBlocks(RewardRoom - 1), TArray<int32>{RoomA});
	(void)Upper;
	(void)UpperRoom;
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsAttachTest, "TypicalShooter.LevelRooms.Doors.Attach", LevelRoomsDoorsTest::Flags)
bool FLevelRoomsAttachTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 1; Seed <= 30; ++Seed)
	{
		FLevelRoomLayout Layout = LevelRoomsDoorsTest::MakeLayout();
		FRandomStream Random(Seed);
		const int32 Room = Layout.AddBlock(ELevelRoomKind::SmallArena, {FLevelCell(0, 0, 1), FLevelCell(1, 0, 1)}, 0);
		TestEqual(FString::Printf(TEXT("Seed %d: a room does not attach to a room"), Seed),
			LevelRooms::AttachBlock(Layout, Room, ELevelRoomKind::SmallArena, 2, 3, 0, ELevelDoorState::Open, ELevelAttachDirs::Any, Random), INDEX_NONE);

		const int32 Corridor = LevelRooms::AttachBlock(Layout, Room, ELevelRoomKind::Corridor, 3, 4, 0, ELevelDoorState::Open, ELevelAttachDirs::Any, Random);
		if (!TestNotEqual(FString::Printf(TEXT("Seed %d: a corridor attaches to a room"), Seed), Corridor, int32(INDEX_NONE)))
		{
			continue;
		}
		const FLevelBlock& CorridorBlock = Layout.Blocks[Corridor];
		TestTrue(FString::Printf(TEXT("Seed %d: corridor is a chain"), Seed), LevelRoomShapes::IsChain(CorridorBlock.Cells));
		TestTrue(FString::Printf(TEXT("Seed %d: corridor on the room's layer (no stairs from a room)"), Seed), CorridorBlock.Cells[0].Layer == 1);
		TestEqual(FString::Printf(TEXT("Seed %d: linked by a door"), Seed), Layout.GetLinkedBlocks(Room), TArray<int32>{Corridor});

		const int32 Arena = LevelRooms::AttachBlock(Layout, Corridor, ELevelRoomKind::BigArena, 8, 9, 1, ELevelDoorState::Arena, ELevelAttachDirs::Faces, Random);
		if (TestNotEqual(FString::Printf(TEXT("Seed %d: an arena attaches to the corridor"), Seed), Arena, int32(INDEX_NONE)))
		{
			TestTrue(FString::Printf(TEXT("Seed %d: arena has its fat core"), Seed), LevelRoomShapes::HasFatCore(Layout.Blocks[Arena].Cells));
			TestEqual(FString::Printf(TEXT("Seed %d: arena keeps its zone"), Seed), Layout.Blocks[Arena].Zone, 1);
			TestEqual(FString::Printf(TEXT("Seed %d: arena door state"), Seed), Layout.Doors.Last().State, ELevelDoorState::Arena);
		}

		const int32 Stairs = LevelRooms::AttachBlock(Layout, Corridor, ELevelRoomKind::Corridor, 1, 3, 0, ELevelDoorState::Open, ELevelAttachDirs::Any, Random);
		TestNotEqual(FString::Printf(TEXT("Seed %d: another corridor attaches"), Seed), Stairs, int32(INDEX_NONE));

		TSet<FLevelCell> Seen;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelCell& Cell : Block.Cells)
			{
				TestFalse(FString::Printf(TEXT("Seed %d: cell %s in one block only"), Seed, *Cell.ToString()), Seen.Contains(Cell));
				Seen.Add(Cell);
			}
		}
	}
	return true;
}

#endif
