// A block without any trigger slot (LevelGenerationRules B9): a reward room off an arena is closed by a destructible wall
// too; an upgraded reward or a bonus elevator gets no puzzle and stays shut (no reward, the user's decision).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDestructibleWallArenaTest, "TypicalShooter.LevelRooms.DestructibleWall.Arena", RunBuildTest::Flags)
bool FLevelRoomsDestructibleWallArenaTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	// No slot tiles, no pillars: the arenas' puzzles find no slots.
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = RunBuildTest::MakeBiome();
	Builder->bGenerateOnBeginPlay = false;
	Builder->Rooms = LevelRoomsTest::MakeParams();
	Builder->Rooms.Cover.PillarWeight = 0.f;
	Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
	Builder->Rooms.BonusElevatorCount = {1, 1};
	Builder->Rooms.RewardRoomCount = {2, 2};
	Builder->Rooms.SideRewardRoomShare = 0.f;
	for (FArenaPuzzleChances* Chances : {&Builder->Rooms.Puzzles.SecretRoom, &Builder->Rooms.Puzzles.UpgradedReward, &Builder->Rooms.Puzzles.BonusElevator})
	{
		Chances->Kinds = {{EArenaPuzzleKind::HitTarget, 1.f}};
	}
	Builder->FinishSpawning(FTransform::Identity);

	TMap<ELevelRewardKind, int32> Checked;
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
			const FLevelRewardSpot& Reward = Layout.Rewards[Spot.Reward];
			const FString What = FString::Printf(TEXT("Seed %d puzzle %d"), Seed, Index);
			TestEqual(What + TEXT(": no triggers"), Spot.Spec.TriggerCount, 0);
			TestFalse(What + TEXT(": no puzzle actor"), IsValid(Builder->GetPuzzles()[Index]));
			++Checked.FindOrAdd(Reward.Kind);
			if (Reward.Kind == ELevelRewardKind::Secret)
			{
				const ALevelDoor* Wall = Builder->GetDoors()[Layout.FindDoor(Layout.GetBlockAt(Reward.Cell), Spot.Block)];
				TestTrue(What + TEXT(": the reward room off an arena gets a destructible wall"), Layout.Blocks[Spot.Block].IsArena() && Wall->IsDestructible());
			}
		}
		for (const ALevelBonusElevator* Elevator : Builder->GetBonusElevators())
		{
			TestEqual(FString::Printf(TEXT("Seed %d: the elevator stays shut"), Seed), Elevator->GetState(), ELevelBonusElevatorState::Waiting);
		}
	}
	TestTrue(TEXT("Reward rooms, upgraded rewards and elevators were checked"),
		Checked.FindRef(ELevelRewardKind::Secret) > 2 && Checked.FindRef(ELevelRewardKind::Upgraded) > 2 && Checked.FindRef(ELevelRewardKind::Elevator) > 0);
	return true;
}

#endif
