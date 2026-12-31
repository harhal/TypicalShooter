// Tests of picking the boss arena's core before it is placed (ArenaCores R2, R3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Tests/LevelRoomsTestFixture.h"
#include "Tests/LevelTileTestPieces.h"

namespace ArenaCoresPickTest
{
	FLevelArenaCoreOption MakeCore(const int32 Entry, const float Weight, const int32 CellCount)
	{
		FLevelArenaCoreOption Core;
		Core.Entry = Entry;
		Core.Weight = Weight;
		Core.Cells.SetNum(CellCount);
		return Core;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresPickOptionsTest, "TypicalShooter.ArenaCores.Pick.CoresOfTheBossArena", LevelRoomsTest::Flags)
bool FArenaCoresPickOptionsTest::RunTest(const FString& Parameters)
{
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	Set->AddTile(ELevelTileRole::Core, ALevelTileTestHallCore::StaticClass(), 1.f);
	Set->AddTile(ELevelTileRole::Core, ALevelTileTestFreeCellsCore::StaticClass(), 3.f);
	ULevelBossArenaStyle* Style = LevelParamsTest::MakeStyle<ULevelBossArenaStyle>();
	Style->TileSet = Set;
	FLevelBiomeRooms Rooms;
	Rooms.BossArenaStyle = Style;
	const TArray<FLevelArenaCoreOption> Cores = LevelRoomStyles::GetPlanParams(Rooms, LevelRoomsTest::MakeParams()).BossArenaCores;
	if (TestEqual(TEXT("A core per entry of its set"), Cores.Num(), 2))
	{
		TestEqual(TEXT("The entry"), Cores[1].Entry, 1);
		TestEqual(TEXT("The entry's weight"), Cores[1].Weight, 3.f);
		TestEqual(TEXT("The core's cells"), Cores[0].Cells.Num(), GetDefault<ALevelTileTestHallCore>()->Cells.Num());
		TestEqual(TEXT("The other's"), Cores[1].Cells.Num(), GetDefault<ALevelTileTestFreeCellsCore>()->Cells.Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaCoresPickOrderTest, "TypicalShooter.ArenaCores.Pick.CoresByWeight", LevelRoomsTest::Flags)
bool FArenaCoresPickOrderTest::RunTest(const FString& Parameters)
{
	using namespace ArenaCoresPickTest;
	const TArray<FLevelArenaCoreOption> Cores = {MakeCore(0, 1.f, 7), MakeCore(1, 9.f, 7), MakeCore(2, 0.f, 7), MakeCore(3, 1.f, 0)};
	int32 HeavyFirst = 0;
	constexpr int32 Count = 200;
	for (int32 Seed = 1; Seed <= Count; ++Seed)
	{
		FRandomStream Random(Seed);
		const TArray<int32> Order = LevelArenaOptions::OrderCores(Cores, Random);
		if (!TestTrue(TEXT("Both usable cores, each once, the others never"), Order.Num() == 2 && Order.Contains(0) && Order.Contains(1)))
		{
			return false;
		}
		HeavyFirst += Order[0] == 1 ? 1 : 0;
		FRandomStream Same(Seed);
		TestTrue(TEXT("The same order for the same seed"), LevelArenaOptions::OrderCores(Cores, Same) == Order);
	}
	TestTrue(FString::Printf(TEXT("The heavier one is first more often (%d of %d)"), HeavyFirst, Count), HeavyFirst > Count * 3 / 4 && HeavyFirst < Count);
	return true;
}

#endif
