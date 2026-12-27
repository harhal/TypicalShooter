// Tests for the order of the generation (TileStates R25, R26, R30, R32): a working level first, its main route, then the
// complications that leave the route alone; broken doors only where there is no passage.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"

namespace TileStatesGenRouteTest
{
	/** Everything works: no sources, no puzzles, nothing broken; the bypasses are open ways. */
	int32 CheckWorking(FAutomationTestBase& Test, const FLevelRoomLayout& Layout)
	{
		const FString What = FString::Printf(TEXT("Seed %d: "), Layout.Seed);
		Test.TestTrue(What + TEXT("nothing powers anything yet"), Layout.Mechanisms.IsEmpty() && Layout.Puzzles.IsEmpty());
		int32 Bypasses = 0;
		for (const FLevelDoor& Door : Layout.Doors)
		{
			Test.TestFalse(What + TEXT("no broken or waiting doors"), Door.State == ELevelDoorState::Broken || Door.State == ELevelDoorState::Mechanism);
			Bypasses += Door.bBypass ? 1 : 0;
			Test.TestTrue(What + TEXT("a bypass is open"), !Door.bBypass || LevelRoomGraph::IsFreePassage(Door));
		}
		return Bypasses;
	}

	void CheckRoute(FAutomationTestBase& Test, const FLevelRoomLayout& Layout)
	{
		const FString What = FString::Printf(TEXT("Seed %d: "), Layout.Seed);
		const TArray<int32>& Route = Layout.MainRoute;
		if (!Test.TestTrue(What + TEXT("a main route"), Route.Num() >= 2))
		{
			return;
		}
		Test.TestEqual(What + TEXT("from the entrance"), Route[0], Layout.Entrance);
		Test.TestEqual(What + TEXT("to the boss arena (BossArena R3)"), Route.Last(), Layout.BossArena);
		const TArray<int32> Arenas = Route.FilterByPredicate([&Layout](const int32 Block) { return Layout.BigArenas.Contains(Block); });
		Test.TestEqual(What + TEXT("through every big arena in order"), Arenas, Layout.BigArenas);
		for (int32 Index = 1; Index < Route.Num(); ++Index)
		{
			const int32 Door = Layout.FindDoor(Route[Index - 1], Route[Index]);
			Test.TestTrue(What + TEXT("over free doors, no bypass"), Layout.Doors.IsValidIndex(Door)
				&& LevelRoomGraph::IsFreePassage(Layout.Doors[Door]) && !Layout.Doors[Door].bBypass);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesGenRouteTest, "TypicalShooter.TileStates.Gen.Route", LevelRoomsTest::Flags)
bool FTileStatesGenRouteTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesGenRouteTest;
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.BypassCount = 2;
	int32 Bypasses = 0, Broken = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		FRandomStream Random;
		if (!LevelRoomsTest::BuildWorking(Seed, Params, Layout, Random))
		{
			continue;
		}
		Bypasses += CheckWorking(*this, Layout);
		CheckRoute(*this, Layout);
		const TArray<int32> Route = Layout.MainRoute;
		const int32 Passages = Layout.Doors.Num();

		LevelRooms::Complicate(Layout, Params, Random);
		TestEqual(FString::Printf(TEXT("Seed %d: the complications keep the route"), Seed), Layout.MainRoute, Route);
		CheckRoute(*this, Layout);
		for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
		{
			const bool bBroken = Layout.Doors[Index].State == ELevelDoorState::Broken;
			TestEqual(FString::Printf(TEXT("Seed %d: only added doors are broken, where there was no passage"), Seed), bBroken, Index >= Passages);
			Broken += bBroken ? 1 : 0;
		}
	}
	TestTrue(TEXT("Bypasses and broken doors seen"), Bypasses > 0 && Broken > 0);
	return true;
}

#endif
