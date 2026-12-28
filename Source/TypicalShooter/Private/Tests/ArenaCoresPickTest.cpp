// Tests of picking an arena's style and core before the arena is placed (ArenaCores R2, R3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Tests/LevelRoomsTestFixture.h"
#include "Tests/LevelTileTestPieces.h"

namespace ArenaCoresPickTest
{
	template <typename TStyle>
	TStyle* MakeStyleWithCores()
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		Set->AddTile(ELevelTileRole::Core, ALevelTileTestHallCore::StaticClass(), 1.f);
		Set->AddTile(ELevelTileRole::Core, ALevelTileTestFreeCellsCore::StaticClass(), 3.f);
		TStyle* Style = LevelParamsTest::MakeStyle<TStyle>();
		Style->TileSet = Set;
		return Style;
	}

	void CheckCores(FAutomationTestBase& Test, const FString& What, const FLevelArenaStyleOption& Option)
	{
		if (Test.TestEqual(What + TEXT(": a core per entry of its set"), Option.Cores.Num(), 2))
		{
			Test.TestEqual(What + TEXT(": the entry"), Option.Cores[1].Entry, 1);
			Test.TestEqual(What + TEXT(": the entry's weight"), Option.Cores[1].Weight, 3.f);
			Test.TestEqual(What + TEXT(": the core's cells"), Option.Cores[0].Cells.Num(), GetDefault<ALevelTileTestHallCore>()->Cells.Num());
			Test.TestEqual(What + TEXT(": the other's"), Option.Cores[1].Cells.Num(), GetDefault<ALevelTileTestFreeCellsCore>()->Cells.Num());
		}
	}

	FLevelArenaCoreOption MakeCore(const int32 Entry, const float Weight, const int32 CellCount)
	{
		FLevelArenaCoreOption Core;
		Core.Entry = Entry;
		Core.Weight = Weight;
		Core.Cells.SetNum(CellCount);
		return Core;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresPickOptionsTest, "TypicalShooter.ArenaCores.Pick.OptionsOfTheBiome", LevelRoomsTest::Flags)
bool FArenaCoresPickOptionsTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresPickTest;
	FLevelBiomeRooms Rooms;
	Rooms.BigArenaStyles.Add({MakeStyleWithCores<ULevelArenaStyle>(), 1.f});
	Rooms.SmallArenaStyles.Add({MakeStyleWithCores<ULevelArenaStyle>(), 1.f});
	Rooms.BossArenaStyle = MakeStyleWithCores<ULevelBossArenaStyle>();
	const FLevelRoomsParams Params = LevelRoomStyles::GetPlanParams(Rooms, LevelRoomsTest::MakeParams());
	if (TestEqual(TEXT("A big arena style"), Params.BigArenaStyles.Num(), 1) && TestEqual(TEXT("A small arena style"), Params.SmallArenaStyles.Num(), 1))
	{
		CheckCores(*this, TEXT("Big"), Params.BigArenaStyles[0]);
		CheckCores(*this, TEXT("Small"), Params.SmallArenaStyles[0]);
	}
	CheckCores(*this, TEXT("Boss"), Params.BossArenaStyle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresPickOrderTest, "TypicalShooter.ArenaCores.Pick.CoresByWeight", LevelRoomsTest::Flags)
bool FArenaCoresPickOrderTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresPickTest;
	FLevelArenaStyleOption Style;
	Style.Cores = {MakeCore(0, 1.f, 7), MakeCore(1, 9.f, 7), MakeCore(2, 0.f, 7), MakeCore(3, 1.f, 0)};
	int32 HeavyFirst = 0;
	constexpr int32 Count = 200;
	for (int32 Seed = 1; Seed <= Count; ++Seed)
	{
		FRandomStream Random(Seed);
		const TArray<int32> Order = LevelArenaOptions::OrderCores(Style, Random);
		if (!TestTrue(TEXT("Both usable cores, each once, the others never"), Order.Num() == 2 && Order.Contains(0) && Order.Contains(1)))
		{
			return false;
		}
		HeavyFirst += Order[0] == 1 ? 1 : 0;
		FRandomStream Same(Seed);
		TestTrue(TEXT("The same order for the same seed"), LevelArenaOptions::OrderCores(Style, Same) == Order);
	}
	TestTrue(FString::Printf(TEXT("The heavier one is first more often (%d of %d)"), HeavyFirst, Count), HeavyFirst > Count * 3 / 4 && HeavyFirst < Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresPickSmallArenasTest, "TypicalShooter.ArenaCores.Pick.StyleInThePlan", LevelRoomsTest::Flags)
bool FArenaCoresPickSmallArenasTest::RunTest(const FString& Parameters)
{
	FLevelBiomeRooms Rooms;
	for (const float Weight : {1.f, 0.f, 1.f})
	{
		Rooms.BigArenaStyles.Add({LevelParamsTest::MakeStyle<ULevelArenaStyle>(), Weight});
		Rooms.SmallArenaStyles.Add({LevelParamsTest::MakeStyle<ULevelArenaStyle>(), Weight});
	}
	const FLevelRoomsParams Params = LevelRoomStyles::GetPlanParams(Rooms, LevelRoomsTest::MakeParams());
	TSet<int32> Seen;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			continue;
		}
		const TArray<const ULevelRoomStyle*> Styles = LevelRoomStyles::Pick(Rooms, Layout);
		for (int32 Id = 0; Id < Layout.Blocks.Num(); ++Id)
		{
			const FLevelBlock& Block = Layout.Blocks[Id];
			const TArray<FLevelArenaStyleEntry>* Entries = LevelRoomStyles::GetArenaEntries(Rooms, Block.Kind);
			if (Entries && TestTrue(FString::Printf(TEXT("Seed %d, arena %d: the plan picked its style"), Seed, Id), Entries->IsValidIndex(Block.StyleEntry)))
			{
				TestEqual(TEXT("The built style is the plan's"), Styles[Id], static_cast<const ULevelRoomStyle*>((*Entries)[Block.StyleEntry].Style.Get()));
				Seen.Add(Block.StyleEntry);
			}
		}
	}
	TestTrue(TEXT("Both weighted styles, never the one without a weight"), Seen.Num() == 2 && !Seen.Contains(1));
	return true;
}

#endif
