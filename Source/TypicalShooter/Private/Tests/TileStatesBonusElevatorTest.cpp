// Tests for the bonus elevator as a chain of power (TileStates R20-R22): its puzzle calls the cab, the arrived cab powers
// the door, a player coming up to it lets the boss out, the beaten boss powers the exit; the door stays open in the boss
// fight only, else it works like any other; the fight seals the exit.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ItemsContainer.h"
#include "RunBuildTestFixture.h"
#include "ShootingTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "TileStatesTestActors.h"

namespace TileStatesBonusElevatorTest
{
	ALevelArena* SpawnArena(UWorld& World)
	{
		const FLevelRoomGeometry Geometry{800.f, 600.f};
		const FTransform At(Geometry.GetCellLocation(FLevelCell(0, 0, 0)));
		ALevelArena* Arena = World.SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), At);
		Arena->Cells = {FLevelCell(0, 0, 0)};
		Arena->Geometry = Geometry;
		Arena->SpawnPoints = {At};
		Arena->FirstWaveDelay = 0.1f;
		Arena->FinishSpawning(At);
		return Arena;
	}

	void WinFight(const ShootingTest::FWorldFixture& Fixture)
	{
		Fixture.Tick(0.5f);
		for (TActorIterator<AEnemyCharacter> It(Fixture.World); It; ++It)
		{
			It->Destroy();
		}
		Fixture.Tick(0.5f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesBonusElevatorTest, "TypicalShooter.TileStates.BonusElevator.Chain", ShootingTest::Flags)
bool FTileStatesBonusElevatorTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesBonusElevatorTest;
	const ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelArena* Arena = SpawnArena(World);
	const FTransform DoorAt(FVector(400.f, 0.f, 0.f));
	ALevelDoor* Door = World.SpawnActorDeferred<ALevelDoor>(ALevelDoor::StaticClass(), DoorAt);
	Door->SetState(ELevelDoorState::Elevator);
	Door->FinishSpawning(DoorAt);
	Arena->Doors.Add(Door);
	ALevelExit* Exit = World.SpawnActor<ALevelExit>(FVector(1200.f, 0.f, 0.f), FRotator::ZeroRotator);
	Arena->Objects.Add(Exit->GetStates());
	const FTransform At(FVector(800.f, 0.f, 0.f));
	ALevelBonusElevator* Elevator = World.SpawnActorDeferred<ALevelBonusElevator>(ALevelBonusElevator::StaticClass(), At);
	Elevator->Arena = Arena;
	Elevator->Geometry = Arena->Geometry;
	Elevator->Cell = Arena->Geometry.FindCell(At.GetLocation());
	Elevator->Door = Door;
	Elevator->Exit = Exit;
	Elevator->BossClass = AEnemyCharacter::StaticClass();
	Elevator->FinishSpawning(At);
	ATileStatesTestObject* Puzzle = World.SpawnActor<ATileStatesTestObject>();
	Elevator->GetStates()->AddSource(Puzzle->State);

	TestTrue(TEXT("Nothing solved: elevator, door and exit await power"), Elevator->GetStates()->GetState() == ETileState::AwaitingPower
		&& Door->GetStates()->GetState() == ETileState::AwaitingPower && Exit->GetStates()->GetState() == ETileState::AwaitingPower);

	// The cab comes while the arena still fights: the boss waits.
	FEnemyWave Wave;
	Wave.Enemies.Add({AEnemyCharacter::StaticClass(), 1});
	Arena->StartFight({Wave});
	Puzzle->State->SetPowering(true);
	TestTrue(TEXT("The arrived cab powers the door"), Elevator->GetStates()->IsPowering());
	TestTrue(TEXT("A common fight seals it like any door (R21a)"), Door->IsArenaLocked() && !Door->IsOpen());
	TestEqual(TEXT("The boss waits for the arena"), Arena->GetFightsOver(), 0);
	WinFight(Fixture);
	const FVector Far(-200.f, 0.f, 90.f);
	const FVector AtDoor(150.f, 0.f, 90.f);
	APawn* Player = World.SpawnActor<ADefaultPawn>(Far, FRotator::ZeroRotator);
	Fixture.Tick(1.f);
	TestTrue(TEXT("The arena is won: the door is ready, shut until a player comes (R21)"), Door->GetStates()->CanUse() && !Door->IsOpen());
	TestTrue(TEXT("The boss waits for the player"), !Arena->IsFighting() && Arena->GetFightsOver() == 1);

	APawn* Late = World.SpawnActor<ADefaultPawn>(FVector(-1200.f, 0.f, 90.f), FRotator::ZeroRotator);
	Player->SetActorLocation(AtDoor);
	Fixture.Tick(1.f);
	TestTrue(TEXT("Not all players are in the arena: the door does not let the boss out"), !Door->IsOpen() && !Elevator->IsFightingBoss() && !Arena->IsFighting());
	Late->SetActorLocation(Far);
	Fixture.Tick(0.5f);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("The player at the door: it opens, the boss steps out"), Door->IsOpen() && Elevator->IsFightingBoss() && Arena->IsFighting());
	Player->SetActorLocation(Far);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("The door stays open all the fight"), Door->IsOpen() && !Door->IsArenaLocked());
	TestEqual(TEXT("The fight seals the exit (R22)"), Exit->GetStates()->GetState(), ETileState::Sealed);
	TestNull(TEXT("No reward yet"), Elevator->GetRewardContainer());

	WinFight(Fixture);
	TestTrue(TEXT("The beaten boss powers the exit"), Elevator->GetBossPower()->IsPowering() && Exit->GetStates()->GetState() == ETileState::Ready);
	TestNotNull(TEXT("The reward is given out"), Elevator->GetRewardContainer());
	for (TActorIterator<AEnemyCharacter> It(&World); It; ++It)
	{
		It->Destroy();
	}
	Fixture.Tick(0.5f);
	TestTrue(TEXT("The boss beaten, the door works like any other: shut with nobody near"), Door->GetStates()->CanUse() && !Door->IsOpen());
	Player->SetActorLocation(AtDoor);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("... open for a player"), Door->IsOpen());
	TestFalse(TEXT("... with no second boss"), Arena->IsFighting());
	Player->SetActorLocation(Far);
	const AItemsContainer* Reward = Elevator->GetRewardContainer();
	Arena->StartFight({Wave});
	Fixture.Tick(0.5f);
	TestTrue(TEXT("... and sealed by a fight"), Door->IsArenaLocked() && !Door->IsOpen());
	WinFight(Fixture);
	TestTrue(TEXT("Once"), Elevator->GetRewardContainer() == Reward);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesShaftRoomTest, "TypicalShooter.TileStates.BonusElevator.ShaftRoom", ShootingTest::Flags)
bool FTileStatesShaftRoomTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = RunBuildTest::MakeBiome();
	int32 Checked = 0;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->FinishSpawning(FTransform::Identity);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Builder->GetExits().Num(); ++Index)
		{
			const ALevelExit* Exit = Builder->GetExits()[Index];
			const int32 Shaft = Index == 0 ? Layout.MainExit : Layout.BonusElevators[Index - 1].Block;
			const FLevelDoor& Door = Layout.Doors[Layout.GetDoorsOf(Shaft)[0]];
			const TArray<FLevelCell>& Room = Layout.Blocks[Door.BlockA == Shaft ? Door.BlockB : Door.BlockA].Cells;
			for (const ALevelArena* Arena : Builder->GetArenas())
			{
				const bool bItsRoom = Arena->Cells == Room;
				Checked += bItsRoom ? 1 : 0;
				TestEqual(TEXT("A fight in the room of the shaft's door seals the exit (R22)"), Arena->Objects.Contains(Exit->GetStates()), bItsRoom);
			}
		}
		Builder->Destroy();
	}
	TestTrue(TEXT("Shafts at arenas seen"), Checked > 0);
	return true;
}

#endif
