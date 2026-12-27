// Tests for a mechanism as a power source (TileStates R1a, R3, R8, R9): its door follows the resource in and out, a fight
// seals it while it keeps powering. The builder's links: LevelRooms.LockedDoors.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "InventoryComponent.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/States/TileStateInfo.h"
#include "Items/GameItemSettings.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "Tests/TestEnemies.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesMechanismTest, "TypicalShooter.TileStates.Mechanism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesMechanismTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelMechanism* Mechanism = TileTestContent::SpawnSlotObject<ALevelMechanism>(World, ELevelSlotKind::Mechanism);
	const FTransform DoorAt(FVector(1000.f, 0.f, 0.f));
	ALevelDoor* Door = World.SpawnActorDeferred<ALevelDoor>(ALevelDoor::StaticClass(), DoorAt);
	Door->SetState(ELevelDoorState::Mechanism);
	Door->FinishSpawning(DoorAt);
	Door->GetStates()->AddSource(Mechanism->GetStates());
	const ULevelStateComponent& States = *Mechanism->GetStates();
	const ULevelStateComponent& DoorStates = *Door->GetStates();
	const FHhAxialCoord Cell(0, 0);

	TestTrue(TEXT("Empty: ready, gives no power"), States.CanUse() && !States.IsPowering());
	TestEqual(TEXT("Gold lamps only mean awaiting power"), LevelObjectLamps::GetStateRows(*Mechanism)[0]->GetState(), EStateIndicator::Working);
	TestTrue(TEXT("Its door awaits power"), DoorStates.GetState() == ETileState::AwaitingPower);
	Mechanism->InventoryComponent->AddItem(GameItems::MakeSoul(), Cell);
	TestTrue(TEXT("A soul inside: powers its door"), States.IsPowering() && DoorStates.GetState() == ETileState::Ready);
	Mechanism->InventoryComponent->RemoveItem(Cell);
	TestTrue(TEXT("Taken out: the door awaits power again"), !States.IsPowering() && DoorStates.GetState() == ETileState::AwaitingPower);

	Mechanism->InventoryComponent->AddItem(GameItems::MakeSoul(), Cell);
	ALevelArena* Arena = World.SpawnActor<ALevelArena>();
	Arena->Objects = {Mechanism->GetStates()};
	FEnemyWave Wave;
	Wave.Enemies.Add({ATestEnemy::StaticClass(), 1});
	Arena->SpawnPoints = {FTransform(FVector(0.f, 3000.f, 0.f))};
	Arena->StartFight({Wave});
	TestTrue(TEXT("The fight seals it"), States.GetState() == ETileState::Sealed);
	TestEqual(TEXT("Fight lamps"), LevelObjectLamps::GetStateRows(*Mechanism)[0]->GetState(), EStateIndicator::Fight);
	TestTrue(TEXT("Sealed, it keeps powering"), States.IsPowering() && DoorStates.GetState() == ETileState::Ready);
	for (TActorIterator<AEnemyCharacter> It(&World); It; ++It)
	{
		It->Destroy();
	}
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Ready again after the fight"), Arena->IsCleared() && States.CanUse());

	const FTileStateInfo Info = TileStates::Describe(TileTestContent::GetSlotPrefab(ELevelSlotKind::Mechanism));
	TestTrue(TEXT("Its prefab supports every state"), Info.Supports(ETileState::Broken) && Info.Supports(ETileState::Sealed) && Info.Supports(ETileState::AwaitingPower));
	TestEqual(TEXT("A soul's effort"), Info.Effort, 3);
	return true;
}

#endif
