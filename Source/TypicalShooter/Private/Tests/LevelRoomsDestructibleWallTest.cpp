// A reward room whose puzzle found no slots is closed by a destructible wall instead (LevelGenerationRules A8).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "RunBuildTestFixture.h"
#include "EngineUtils.h"
#include "ItemsContainer.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/SimpleDamageReceiverComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDestructibleWallTest, "TypicalShooter.LevelRooms.DestructibleWall", RunBuildTest::Flags)
bool FLevelRoomsDestructibleWallTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	// No wall niche tile: the corridors' puzzles find no slots.
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->bGenerateOnBeginPlay = false;
	Builder->Rooms = LevelRoomsTest::MakeParams();
	Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(0.f);
	Builder->Rooms.BonusElevatorCount = {0, 0};
	Builder->Rooms.RewardRoomCount = {2, 2};
	Builder->Rooms.SideRewardRoomShare = 1.f;
	Builder->Rooms.Puzzles.SecretRoom.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
	Builder->FinishSpawning(FTransform::Identity);

	int32 Walls = 0;
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
			const ELevelRoomKind Kind = Layout.Blocks[Spot.Block].Kind;
			if (Kind != ELevelRoomKind::Corridor && Kind != ELevelRoomKind::Normal)
			{
				continue;
			}
			const FLevelCell RewardCell = Layout.Rewards[Spot.Reward].Cell;
			ALevelDoor* Wall = Builder->GetDoors()[Layout.FindDoor(Layout.GetBlockAt(RewardCell), Spot.Block)];
			TestTrue(TEXT("No puzzle without slots"), !IsValid(Builder->GetPuzzles()[Index]));
			TestTrue(TEXT("The wall is destructible"), Wall->IsDestructible());
			TestFalse(TEXT("It is shut"), Wall->IsOpen());
			bool bReward = false;
			for (TActorIterator<AItemsContainer> It(&World); It; ++It)
			{
				bReward |= Builder->GetGeometry().FindCell(It->GetActorLocation()) == RewardCell;
			}
			TestTrue(TEXT("Its reward waits inside"), bReward);

			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Wall->DestructibleDurability * 0.5f);
			USimpleDamageReceiverComponent* Receiver = Wall->FindComponentByClass<USimpleDamageReceiverComponent>();
			if (!TestNotNull(TEXT("It takes shots"), Receiver))
			{
				continue;
			}
			Receiver->ReceiveShotDamage(Damage, FHitResult());
			Fixture.Tick(0.1f);
			TestFalse(TEXT("Half the durability: still shut"), Wall->IsOpen());
			Receiver->ReceiveShotDamage(Damage, FHitResult());
			Fixture.Tick(0.1f);
			TestTrue(TEXT("Shot through: open"), Wall->IsOpen());
			++Walls;
		}
	}
	TestTrue(TEXT("Some destructible walls checked"), Walls > 2);
	return true;
}

#endif
