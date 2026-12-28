// Tests of big and small arenas shaped by their cores in a whole plan (ArenaCores R1-R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/ArenaCoresTestFixture.h"
#include "Tests/LevelRoomsTestFixture.h"

namespace ArenaCoresArenasTest
{
	/** Runs Check on every arena of Kind over the seeds; false if too few seeds gave a level. */
	bool ForArenas(FAutomationTestBase& Test, const FLevelRoomsParams& Params, const ELevelRoomKind Kind,
		const TFunctionRef<void(const FString&, const FLevelRoomLayout&, int32)> Check)
	{
		int32 Built = 0;
		for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
		{
			FLevelRoomLayout Layout;
			if (!LevelRoomsTest::BuildWithDoors(Seed, Params, Layout))
			{
				continue;
			}
			++Built;
			for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
			{
				if (Layout.Blocks[Id].Kind == Kind)
				{
					Check(FString::Printf(TEXT("Seed %d, arena %d: "), Seed, Id), Layout, Id);
				}
			}
		}
		return Test.TestTrue(FString::Printf(TEXT("Most seeds fit (%d)"), Built), Built * 4 >= LevelRoomsTest::SeedCount * 3);
	}

	void CheckShape(FAutomationTestBase& Test, const FString& What, const FLevelRoomLayout& Layout, const int32 Arena, const int32 CellCount)
	{
		const FLevelBlock& Block = Layout.Blocks[Arena];
		Test.TestEqual(What + TEXT("the core's cells"), Block.Cells.Num(), CellCount);
		Test.TestEqual(What + TEXT("the core is remembered"), Block.Core.Entry, ArenaCoresTest::HexEntry);
		for (const int32 Door : Layout.GetDoorsOf(Arena))
		{
			Test.TestFalse(What + TEXT("doors on passable cells"),
				Layout.IsBlockingCell(Layout.Doors[Door].Cell) || Layout.IsBlockingCell(Layout.Doors[Door].GetOtherCell()));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresArenasShapeTest, "TypicalShooter.ArenaCores.Arenas.ShapeOfTheCore", LevelRoomsTest::Flags)
bool FArenaCoresArenasShapeTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresArenasTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.BigArenaStyles = {ArenaCoresTest::MakeHexStyle(2)};
	Params.SmallArenaStyles = {ArenaCoresTest::MakeHexStyle(1)};
	Params.BossArenaStyle = ArenaCoresTest::MakeHexStyle(2);
	ForArenas(*this, Params, ELevelRoomKind::BigArena, [this](const FString& What, const FLevelRoomLayout& Layout, const int32 Arena) { CheckShape(*this, What, Layout, Arena, 19); });
	ForArenas(*this, Params, ELevelRoomKind::SmallArena, [this](const FString& What, const FLevelRoomLayout& Layout, const int32 Arena) { CheckShape(*this, What, Layout, Arena, 7); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresArenasNextCoreTest, "TypicalShooter.ArenaCores.Arenas.NextCoreWhenOneDoesNotFit", LevelRoomsTest::Flags)
bool FArenaCoresArenasNextCoreTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresArenasTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	FLevelArenaStyleOption Style = ArenaCoresTest::MakeHexStyle(1);
	// A line longer than the level is wide, and tried first almost always.
	FLevelArenaCoreOption Huge;
	for (int32 Index = 0; Index <= 2 * (Params.Radius + Params.Overflow) + 1; ++Index)
	{
		Huge.Cells.Add({FHhAxialCoord(Index, 0), ELevelTileCellRole::Free});
	}
	Huge.Entry = 0;
	Huge.Weight = 1000.f;
	Style.Cores.Insert(Huge, 0);
	Params.BigArenaStyles = Params.SmallArenaStyles = {Style};
	for (const ELevelRoomKind Kind : {ELevelRoomKind::BigArena, ELevelRoomKind::SmallArena})
	{
		ForArenas(*this, Params, Kind, [this](const FString& What, const FLevelRoomLayout& Layout, const int32 Arena) { CheckShape(*this, What, Layout, Arena, 7); });
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresArenasTallTest, "TypicalShooter.ArenaCores.Arenas.TallWhereItFits", LevelRoomsTest::Flags)
bool FArenaCoresArenasTallTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresArenasTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.BigArenaStyles = {ArenaCoresTest::MakeHexStyle(2, ELevelRoomHeight::Tall)};
	int32 Arenas = 0;
	int32 WithLayerAbove = 0;
	ForArenas(*this, Params, ELevelRoomKind::BigArena, [&](const FString& What, const FLevelRoomLayout& Layout, const int32 Arena)
	{
		CheckShape(*this, What, Layout, Arena, 19);
		++Arenas;
		WithLayerAbove += Layout.Blocks[Arena].Cells[0].Layer + 1 < Params.LayerCount ? 1 : 0;
	});
	TestTrue(FString::Printf(TEXT("Most have a layer above (%d of %d)"), WithLayerAbove, Arenas), WithLayerAbove * 2 > Arenas);
	return true;
}

#endif
