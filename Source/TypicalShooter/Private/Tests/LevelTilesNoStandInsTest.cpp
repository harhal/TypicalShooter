// Everything the builder puts on a level is a tile of its room's set: nothing stands in for a role the set lacks
// (BiomeSettings R13). Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "ItemsContainer.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesNoStandInsTest, "TypicalShooter.LevelTiles.NoStandIns", RunBuildTest::Flags)
bool FLevelTilesNoStandInsTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelTileSet* Empty = NewObject<ULevelTileSet>();
	for (ULevelRoomStyle* Style : LevelBiomeTest::GetStyles(*Biome))
	{
		Style->TileSet = Empty;
	}
	// Without a core the boss arena has no shape and there is no level.
	LevelBiomeTest::EnsureBossCore(*Biome);
	const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	if (!TestTrue(TEXT("A layout with cover"), Builder->GetLayout().Covers.Num() > 0))
	{
		return false;
	}
	for (TActorIterator<ALevelTileActor> It(Fixture.World); It; ++It)
	{
		if (!It->IsA<ALevelTileTestArenaCore>())
		{
			AddError(FString::Printf(TEXT("A piece without a tile: %s"), *It->GetClass()->GetName()));
		}
	}
	TestFalse(TEXT("No cover"), static_cast<bool>(TActorIterator<ALevelCover>(Fixture.World)));
	TestFalse(TEXT("No exits"), static_cast<bool>(TActorIterator<ALevelExit>(Fixture.World)));
	TestFalse(TEXT("No doors"), static_cast<bool>(TActorIterator<ALevelDoor>(Fixture.World)));
	TestFalse(TEXT("No cabs"), static_cast<bool>(TActorIterator<ALevelElevatorCab>(Fixture.World)));
	TestFalse(TEXT("No containers, mechanisms, offers"), static_cast<bool>(TActorIterator<AItemsContainer>(Fixture.World)));
	TestFalse(TEXT("No puzzles"), static_cast<bool>(TActorIterator<AArenaPuzzle>(Fixture.World)));
	for (const ALevelArena* Arena : Builder->GetArenas())
	{
		TestFalse(TEXT("No reward point of a stand-in"), Arena->Rewards.ContainsByPredicate([](const FLevelArenaReward& Reward) { return Reward.Point != nullptr; }));
	}
	TestEqual(TEXT("Places of the doors kept"), Builder->GetDoors().Num(), Builder->GetLayout().Doors.Num());
	TestEqual(TEXT("Places of the covers kept"), Builder->GetCovers().Num(), Builder->GetLayout().Covers.Num());
	return true;
}

#endif
