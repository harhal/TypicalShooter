// Tests for ALevelDoor in a bare world: states, auto opening, arena locks, unsealing, broken bars (LevelRooms R7).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/Rooms/LevelDoor.h"

namespace LevelRoomsDoorTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ALevelDoor* SpawnDoor(UWorld& World, const ELevelDoorState State, const FVector& Location = FVector::ZeroVector)
	{
		const FTransform Transform(Location);
		ALevelDoor* Door = World.SpawnActorDeferred<ALevelDoor>(ALevelDoor::StaticClass(), Transform);
		Door->SetState(State);
		Door->FinishSpawning(Transform);
		return Door;
	}

	bool Blocks(const ALevelDoor& Door)
	{
		return Door.GetPanel()->IsCollisionEnabled() || Door.GetBars()[0]->IsCollisionEnabled();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorAutoTest, "TypicalShooter.LevelRooms.Door.Auto", LevelRoomsDoorTest::Flags)
bool FLevelRoomsDoorAutoTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsDoorTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelDoor* Door = SpawnDoor(*Fixture.World, ELevelDoorState::Unlocked);
	TestTrue(TEXT("Doors replicate"), Door->GetIsReplicated());
	ALevelDoor* Open = SpawnDoor(*Fixture.World, ELevelDoorState::Open, FVector(5000.f, 0.f, 0.f));
	TestTrue(TEXT("An open door is open"), Open->IsOpen() && !Blocks(*Open));

	Fixture.Tick(0.5f);
	TestFalse(TEXT("Closed while nobody is near"), Door->IsOpen());
	TestTrue(TEXT("A closed door blocks"), Blocks(*Door));
	APawn* Pawn = Fixture.World->SpawnActor<ADefaultPawn>(FVector(150.f, 50.f, 90.f), FRotator::ZeroRotator);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Opens when a pawn comes near"), Door->IsOpen());
	TestFalse(TEXT("An open door lets through"), Blocks(*Door));
	Pawn->SetActorLocation(FVector(2000.f, 0.f, 90.f));
	Fixture.Tick(0.5f);
	TestFalse(TEXT("Closes when the pawn leaves"), Door->IsOpen());
	Pawn->SetActorLocation(FVector(100.f, 0.f, 90.f + 2000.f));
	Fixture.Tick(0.5f);
	TestFalse(TEXT("A pawn on another layer does not open it"), Door->IsOpen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsDoorLocksTest, "TypicalShooter.LevelRooms.Door.Locks", LevelRoomsDoorTest::Flags)
bool FLevelRoomsDoorLocksTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsDoorTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelDoor* Arena = SpawnDoor(*Fixture.World, ELevelDoorState::Arena);
	ALevelDoor* Mechanism = SpawnDoor(*Fixture.World, ELevelDoorState::Mechanism, FVector(0.f, 1000.f, 0.f));
	ALevelDoor* Broken = SpawnDoor(*Fixture.World, ELevelDoorState::Broken, FVector(0.f, 2000.f, 0.f));
	ALevelDoor* Wall = SpawnDoor(*Fixture.World, ELevelDoorState::RewardRoomWall, FVector(0.f, 3000.f, 0.f));
	for (const float Y : {0.f, 1000.f, 2000.f, 3000.f})
	{
		Fixture.World->SpawnActor<ADefaultPawn>(FVector(100.f, Y, 90.f), FRotator::ZeroRotator);
	}
	Fixture.Tick(0.5f);
	TestTrue(TEXT("An arena door is auto before the fight"), Arena->IsOpen());
	TestFalse(TEXT("A mechanism door stays shut"), Mechanism->IsOpen());
	TestFalse(TEXT("A broken door never opens"), Broken->IsOpen());
	TestTrue(TEXT("A broken door blocks with bars"), Blocks(*Broken) && Broken->GetBars()[0]->IsVisible() && !Broken->GetPanel()->IsVisible());
	TestFalse(TEXT("A reward room wall stays shut"), Wall->IsOpen());

	Arena->SetArenaLocked(true);
	Fixture.Tick(0.5f);
	TestFalse(TEXT("A locked arena door shuts with a pawn near"), Arena->IsOpen());
	TestTrue(TEXT("and blocks"), Blocks(*Arena));
	Arena->SetArenaLocked(false);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Unlocked after the fight it is auto again"), Arena->IsOpen());

	Mechanism->Unseal();
	Wall->Unseal();
	Broken->Unseal();
	Fixture.Tick(0.5f);
	TestTrue(TEXT("An unsealed mechanism door opens for a pawn"), Mechanism->IsOpen());
	TestTrue(TEXT("An unsealed reward room wall is open"), Wall->IsOpen() && !Blocks(*Wall));
	TestFalse(TEXT("A broken door ignores unsealing"), Broken->IsOpen());
	return true;
}

#endif
