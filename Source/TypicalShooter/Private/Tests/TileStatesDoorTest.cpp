// Tests for a door living by the tile states (TileStates R5-R7, R9, R21a): shut but in Ready, power lost, never closing on
// somebody, the role only as the initial state and settings, lamps by the state.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "TileStatesTestActors.h"

namespace TileStatesDoorTest
{
	ALevelDoor* SpawnDoor(UWorld& World, const ELevelDoorState Role, const float Y)
	{
		const FTransform Transform(FVector(0.f, Y, 0.f));
		ALevelDoor* Door = World.SpawnActorDeferred<ALevelDoor>(ALevelDoor::StaticClass(), Transform);
		Door->SetState(Role);
		Door->FinishSpawning(Transform);
		return Door;
	}

	bool Shows(const ALevelDoor& Door, const EStateIndicator State)
	{
		return Door.GetIndicators()[0]->GetState() == State && Door.GetIndicators()[1]->GetState() == State;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesDoorTest, "TypicalShooter.TileStates.Door",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesDoorTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesDoorTest;
	using S = EStateIndicator;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;

	ULevelStateComponent* Source = World.SpawnActor<ATileStatesTestObject>()->State;
	ALevelDoor* Door = SpawnDoor(World, ELevelDoorState::Mechanism, 0.f);
	APawn* Pawn = World.SpawnActor<ADefaultPawn>(FVector(150.f, 0.f, 90.f), FRotator::ZeroRotator);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("A mechanism door awaits power before its source is linked"), Door->GetStates()->GetState() == ETileState::AwaitingPower);
	TestTrue(TEXT("Awaiting power: shut, gold lamps"), !Door->IsOpen() && Shows(*Door, S::NoPower));
	Door->GetStates()->AddSource(Source);
	Source->SetPowering(true);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Powered: opens for the pawn, working lamps"), Door->IsOpen() && Shows(*Door, S::Working));

	Source->SetPowering(false);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Power lost with a pawn near: shuts again"), !Door->IsOpen() && Shows(*Door, S::NoPower));
	Source->SetPowering(true);
	Fixture.Tick(0.5f);
	Pawn->SetActorLocation(FVector(10.f, 20.f, 90.f));
	Source->SetPowering(false);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Waits for who stands in the doorway"), Door->IsOpen());
	Pawn->SetActorLocation(FVector(150.f, 0.f, 90.f));
	Fixture.Tick(0.5f);
	TestFalse(TEXT("and shuts once they left"), Door->IsOpen());

	Door->GetStates()->SetFight(true);
	Source->SetPowering(true);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Powered during the fight: sealed"), !Door->IsOpen() && Shows(*Door, S::Fight));
	Door->GetStates()->SetFight(false);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("After the fight: by its power"), Door->IsOpen());
	Door->GetStates()->SetBroken(true);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Broken: shut"), !Door->IsOpen() && Shows(*Door, S::Broken));

	ALevelDoor* Elevator = SpawnDoor(World, ELevelDoorState::Elevator, 2000.f);
	TestTrue(TEXT("An elevator door awaits power"), Elevator->GetStates()->GetState() == ETileState::AwaitingPower);
	TestTrue(TEXT("and says so"), Shows(*Elevator, S::NoPower));
	Elevator->GetStates()->AddSource(Source);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Powered: ready like any door, shut with nobody near (R21)"), !Elevator->IsOpen() && Shows(*Elevator, S::Working));
	Elevator->SetHeldOpen(true);
	TestTrue(TEXT("Held open for the boss fight: at once, no lamps"), Elevator->IsOpen() && Shows(*Elevator, S::Hidden));
	Elevator->GetStates()->SetFight(true);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Not shut by that fight (R21a)"), Elevator->IsOpen() && !Elevator->IsArenaLocked());
	Elevator->SetHeldOpen(false);
	TestTrue(TEXT("Not held any more: sealed by a fight"), !Elevator->IsOpen() && Elevator->IsArenaLocked() && Shows(*Elevator, S::Fight));
	Elevator->GetStates()->SetFight(false);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("After it: ready again"), !Elevator->IsOpen() && Shows(*Elevator, S::Working));

	ALevelDoor* Wall = SpawnDoor(World, ELevelDoorState::RewardRoomWall, 4000.f);
	TestTrue(TEXT("A reward room wall awaits power"), Wall->GetStates()->GetState() == ETileState::AwaitingPower && Shows(*Wall, S::NoPower));
	TestTrue(TEXT("A broken door's state"), SpawnDoor(World, ELevelDoorState::Broken, 6000.f)->GetStates()->GetState() == ETileState::Broken);
	TestTrue(TEXT("An open doorway is ready"), SpawnDoor(World, ELevelDoorState::Open, 8000.f)->GetStates()->GetState() == ETileState::Ready);
	return true;
}

#endif
