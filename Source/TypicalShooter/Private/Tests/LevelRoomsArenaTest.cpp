// Tests for ALevelArena in a bare world: entering starts the fight, doors lock, clearing unlocks them and gives rewards
// and opens reward room walls; a second fight through StartFight (LevelRooms R9, R10).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ItemsContainer.h"
#include "ShootingTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

namespace LevelRoomsArenaTest
{
	ALevelDoor* SpawnDoor(UWorld& World, const ELevelDoorState State, const FVector& Location)
	{
		const FTransform Transform(Location);
		ALevelDoor* Door = World.SpawnActorDeferred<ALevelDoor>(ALevelDoor::StaticClass(), Transform);
		Door->SetState(State);
		Door->FinishSpawning(Transform);
		return Door;
	}

	int32 KillEnemies(UWorld& World)
	{
		int32 Killed = 0;
		for (TActorIterator<AEnemyCharacter> It(&World); It; ++It)
		{
			It->Destroy();
			++Killed;
		}
		return Killed;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsArenaFightTest, "TypicalShooter.LevelRooms.ArenaFight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsArenaFightTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsArenaTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	const FLevelRoomGeometry Geometry{800.f, 600.f};
	ALevelDoor* Door = SpawnDoor(World, ELevelDoorState::Arena, Geometry.GetFaceTransform(FLevelCell(1, 0, 0), ELevelCellDir::Right).GetLocation());
	ALevelDoor* Wall = SpawnDoor(World, ELevelDoorState::RewardRoomWall, Geometry.GetFaceTransform(FLevelCell(0, 0, 0), ELevelCellDir::Left).GetLocation());

	ALevelArena* Arena = World.SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), FTransform(Geometry.GetCellLocation(FLevelCell(0, 0, 0))));
	Arena->Cells = {FLevelCell(0, 0, 0), FLevelCell(1, 0, 0)};
	Arena->Geometry = Geometry;
	Arena->SpawnPoints = {FTransform(Geometry.GetCellLocation(FLevelCell(0, 0, 0)))};
	FEnemyWave Wave;
	Wave.Enemies.Add({AEnemyCharacter::StaticClass(), 2});
	Arena->Waves = {Wave};
	Arena->Doors = {Door};
	Arena->RewardRoomWalls = {Wall};
	const ALevelGreyRewardPodium* Podium = World.SpawnActor<ALevelGreyRewardPodium>(Geometry.GetCellLocation(FLevelCell(1, 0, 0)), FRotator::ZeroRotator);
	FLevelArenaReward& Waiting = Arena->Rewards.AddDefaulted_GetRef();
	Waiting.Point = Podium->FindComponentByClass<ULevelRewardPointComponent>();
	Waiting.Quality = 2;
	Waiting.Seed = 5;
	Arena->FirstWaveDelay = 0.5f;
	Arena->FinishSpawning(FTransform(Geometry.GetCellLocation(FLevelCell(0, 0, 0))));
	int32 Fights = 0;
	Arena->GetFightOverDelegate().AddLambda([&Fights](ALevelArena*) { ++Fights; });

	APawn* Player = World.SpawnActor<ADefaultPawn>(Geometry.GetCellLocation(FLevelCell(3, 0, 0)) + FVector(0.f, 0.f, 90.f), FRotator::ZeroRotator);
	Fixture.Tick(0.5f);
	TestEqual(TEXT("Idle while the player is outside"), Arena->GetState(), ELevelArenaState::Idle);
	Player->SetActorLocation(Geometry.GetCellLocation(FLevelCell(1, 0, 0)) + FVector(50.f, 0.f, 90.f));
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Entering starts the fight"), Arena->IsFighting());
	TestTrue(TEXT("Its doors lock"), Door->IsArenaLocked() && !Door->IsOpen());
	Fixture.Tick(1.f);
	TestEqual(TEXT("The wave spawned on the arena"), Arena->GetSpawner() ? Arena->GetSpawner()->GetAliveCount() : 0, 2);
	TestTrue(TEXT("No reward during the fight"), Arena->GetRewardContainers().IsEmpty());

	KillEnemies(World);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Cleared after the wave died"), Arena->IsCleared());
	TestEqual(TEXT("Fight over broadcast"), Fights, 1);
	TestFalse(TEXT("Doors unlock"), Door->IsArenaLocked());
	TestTrue(TEXT("The reward room wall opens"), Wall->IsOpen());
	if (TestEqual(TEXT("The reward appears"), Arena->GetRewardContainers().Num(), 1))
	{
		const AItemsContainer* Reward = Arena->GetRewardContainers()[0];
		TestTrue(TEXT("Reward at its point"), Reward->GetActorLocation().Equals(Arena->Rewards[0].GetLocation(), 1.f));
		TestTrue(TEXT("The point is activated"), Arena->Rewards[0].Point->IsActivated() && Arena->Rewards[0].Point->GetContainer() == Reward);
		TestEqual(TEXT("Reward of its quality"), Reward->LootRarity, 2);
	}
	Fixture.Tick(1.f);
	TestTrue(TEXT("No new fight on re-entering"), Arena->IsCleared());

	TestTrue(TEXT("A second fight starts on demand"), Arena->StartFight({Wave}));
	TestTrue(TEXT("Doors lock again"), Door->IsArenaLocked());
	Fixture.Tick(1.f);
	KillEnemies(World);
	Fixture.Tick(0.5f);
	TestEqual(TEXT("Second fight over"), Fights, 2);
	TestEqual(TEXT("Rewards only once"), Arena->GetRewardContainers().Num(), 1);
	TestFalse(TEXT("Doors unlocked"), Door->IsArenaLocked());
	return true;
}

#endif
