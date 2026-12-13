// The built level's rewards take their rarity along the way (LevelGenerationRules B10) after the puzzles are fitted to the
// slots: the layout, the arenas' reward containers and the bonus elevators all carry it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRewardRarity.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsRarityPathBuiltTest, "TypicalShooter.LevelRooms.RarityPath.Built", RunBuildTest::Flags)
bool FLevelRoomsRarityPathBuiltTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	PuzzleSlotsTestDecor::AddSlotDecor(*Biome);
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->bGenerateOnBeginPlay = false;
	Builder->Rooms = LevelRoomsTest::MakeParams();
	Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
	Builder->Rooms.BypassCount = 3;
	Builder->FinishSpawning(FTransform::Identity);
	const EPowerSourceRefill Resource = GetDefault<ALevelMechanism>()->Resource;

	int32 Raised = 0;
	for (int32 Seed = 1; Seed <= 4; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		FLevelRoomLayout Expected = Layout;
		LevelRewardRarity::Apply(Expected, Builder->Rooms, Resource);
		const TMap<int32, int32> Steps = LevelRewardRarity::FindEasiestSteps(Layout, Builder->Rooms, Resource);
		for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
		{
			const FLevelRewardSpot& Reward = Layout.Rewards[Index];
			const FString What = FString::Printf(TEXT("Seed %d reward %d"), Seed, Index);
			TestEqual(What + TEXT(": rarity along the way"), Reward.Quality, Expected.Rewards[Index].Quality);
			Raised += Steps.FindRef(Layout.GetBlockAt(Reward.Cell)) > 0 ? 1 : 0;
			const int32 ContainerSeed = LevelSeeds::MakeContainerSeed(Layout.Seed, Index);
			for (const ALevelArena* Arena : Builder->GetArenas())
			{
				for (const FLevelArenaReward& Container : Arena->Rewards)
				{
					TestTrue(What + TEXT(": its container carries it"), Container.Seed != ContainerSeed || Container.Quality == Reward.Quality);
				}
			}
		}
		for (int32 Index = 0; Index < Builder->GetBonusElevators().Num(); ++Index)
		{
			TestEqual(FString::Printf(TEXT("Seed %d elevator %d: its reward's rarity"), Seed, Index),
				Builder->GetBonusElevators()[Index]->Reward.Quality, Expected.BonusElevators[Index].Quality);
		}
	}
	TestTrue(TEXT("Some rewards lie behind steps"), Raised > 0);
	return true;
}

#endif
