// A reward point waits until it is activated and gives its container out itself (BiomeSettings R17). Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestActors.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelArena.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsRewardPointTest, "TypicalShooter.LevelRooms.RewardPoint", RunBuildTest::Flags)
bool FLevelRoomsRewardPointTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	const ALevelTileTestPodium* Podium = Fixture.World->SpawnActor<ALevelTileTestPodium>(FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator);
	ULevelRewardPointComponent* Point = Podium->FindComponentByClass<ULevelRewardPointComponent>();
	TestTrue(TEXT("It waits"), !Point->IsActivated() && !Point->GetContainer());
	FLevelRewardSettings Settings;
	Settings.Level = 7;
	Settings.Rarity = 2;
	Settings.Seed = 11;
	const AItemsContainer* Container = Point->ActivateReward(Settings);
	if (!TestNotNull(TEXT("Activated: the container"), Container))
	{
		return false;
	}
	TestTrue(TEXT("Of the point's class"), Container->IsA<ALevelTileTestContainer>());
	TestTrue(TEXT("At the point"), Container->GetActorLocation().Equals(Point->GetComponentLocation(), 1.0));
	TestEqual(TEXT("Level"), Container->LootLevel, 7);
	TestEqual(TEXT("Rarity"), Container->LootRarity, 2);
	TestEqual(TEXT("Seed"), Container->LootSeed, 11);
	TestTrue(TEXT("Only once"), Point->ActivateReward(Settings) == Container);

	// A level's arenas give their rewards out at the points of their tiles.
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	LevelBiomeTest::ReplaceTile(LevelBiomeTest::GetArenaStyle(*Biome), ELevelTileRole::RewardPoint, ALevelTileTestPodium::StaticClass());
	const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, Biome, 7);
	int32 Rewards = 0;
	for (ALevelArena* Arena : Builder->GetArenas())
	{
		for (const FLevelArenaReward& Reward : Arena->Rewards)
		{
			TestNotNull(TEXT("A reward has a point"), Reward.Point.Get());
			const AItemsContainer* Given = Arena->ActivateReward(Reward);
			TestNotNull(TEXT("... that gives it out"), Given);
			Rewards += Given && Given->IsA<ALevelTileTestContainer>() && Given->LootRarity == Reward.Quality ? 1 : 0;
		}
	}
	TestTrue(TEXT("Arena rewards in their tile's container"), Rewards > 0);
	return true;
}

#endif
