// The door's API for its blueprint (NoConstantsInCode R7a): commands obey the level's rules whatever the graph asks, events
// come once per change, the first ones as instant.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelDoorTestActors.h"
#include "ShootingTestFixture.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/States/LevelStateComponent.h"

namespace LevelRoomsDoorApiTest
{
	ALevelDoorTestListener* SpawnDoor(UWorld& World, const ELevelDoorState Role, const float Y)
	{
		const FTransform Transform(FVector(0.f, Y, 0.f));
		ALevelDoorTestListener* Door = World.SpawnActorDeferred<ALevelDoorTestListener>(ALevelDoorTestListener::StaticClass(), Transform);
		Door->SetState(Role);
		Door->FinishSpawning(Transform);
		return Door;
	}

	FString State(const ETileState State, const TCHAR* Suffix = TEXT(""))
	{
		return FString::Printf(TEXT("state %d%s"), static_cast<int32>(State), Suffix);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorApiTest, "TypicalShooter.LevelRooms.DoorApi",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsDoorApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsDoorApiTest;
	using FEvents = TArray<FString>;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;

	ALevelDoorTestListener* Door = SpawnDoor(World, ELevelDoorState::Arena, 0.f);
	TestTrue(TEXT("A door appears in its state at once"), Door->Events == FEvents({State(ETileState::Ready, TEXT("!")), TEXT("shut!")}));
	TestTrue(TEXT("An open one opens at once"), SpawnDoor(World, ELevelDoorState::Open, 1000.f)->Events.Last() == TEXT("open!"));

	Door->Events.Reset();
	TestTrue(TEXT("Opens on request"), Door->CanOpen() && Door->RequestOpen() && Door->IsOpen());
	TestTrue(TEXT("Already open: fine, no second event"), Door->RequestOpen() && Door->Events == FEvents({TEXT("open")}));

	APawn* Pawn = World.SpawnActor<ADefaultPawn>(FVector(10.f, 20.f, 90.f), FRotator::ZeroRotator);
	TestTrue(TEXT("Somebody in the doorway is near too"), Door->IsDoorwayTaken() && Door->IsPawnNear());
	TestTrue(TEXT("Does not close on them"), !Door->RequestClose() && Door->IsOpen());
	Pawn->SetActorLocation(FVector(3000.f, 0.f, 90.f));
	TestFalse(TEXT("Nobody near"), Door->IsPawnNear() || Door->IsDoorwayTaken());
	TestTrue(TEXT("Closes on request"), Door->RequestClose() && !Door->IsOpen());

	Door->RequestOpen();
	Door->Events.Reset();
	Door->SetArenaLocked(true);
	TestTrue(TEXT("A fight shuts it without the graph's help"), !Door->IsOpen());
	TestTrue(TEXT("The graph hears of both"), Door->Events == FEvents({State(ETileState::Sealed), TEXT("shut")}));
	TestTrue(TEXT("Sealed: does not open whatever the graph asks"), !Door->CanOpen() && !Door->RequestOpen() && !Door->IsOpen());
	Door->SetArenaLocked(false);
	Door->SetHeldShut(true);
	TestFalse(TEXT("Held shut: does not open"), Door->RequestOpen());
	Door->SetHeldShut(false);
	Door->SetHeldOpen(true);
	TestTrue(TEXT("Held open: opens by itself, does not close"), Door->IsOpen() && Door->ShouldStayOpen() && !Door->RequestClose());

	TestFalse(TEXT("A broken door"), SpawnDoor(World, ELevelDoorState::Broken, 4000.f)->RequestOpen());
	TestFalse(TEXT("A door without power"), SpawnDoor(World, ELevelDoorState::Mechanism, 5000.f)->RequestOpen());

	ALevelDoorTestListener* Wall = SpawnDoor(World, ELevelDoorState::RewardRoomWall, 6000.f);
	Wall->BreakThrough();
	TestFalse(TEXT("A solid wall cannot be broken through"), Wall->CanOpen());
	Wall->MakeDestructible();
	TestTrue(TEXT("The graph hears it may be shot through"), Wall->IsDestructible() && Wall->Events.Last() == TEXT("destructible"));
	Wall->BreakThrough();
	TestTrue(TEXT("Broken through: it may open"), Wall->CanOpen() && Wall->RequestOpen());
	return true;
}

#endif
