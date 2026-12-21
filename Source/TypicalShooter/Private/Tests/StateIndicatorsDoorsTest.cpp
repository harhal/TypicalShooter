// Tests for the lamp rows of doors and exits (StateIndicators R5, R6): the state follows the door / exit, a door shows
// it on both sides above the doorway, an exit on its inner side under the sign.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "StateIndicators/StateIndicatorComponent.h"

namespace StateIndicatorsDoorsTest
{
	ALevelDoor* SpawnDoor(UWorld& World, const ELevelDoorState State)
	{
		ALevelDoor* Door = World.SpawnActorDeferred<ALevelDoor>(ALevelDoor::StaticClass(), FTransform::Identity);
		Door->SetState(State);
		Door->FinishSpawning(FTransform::Identity);
		return Door;
	}

	/** Both rows show State. */
	bool Shows(const ALevelDoor& Door, const EStateIndicator State)
	{
		const TArray<UStateIndicatorComponent*> Rows = Door.GetIndicators();
		return Rows.Num() == 2 && Rows[0]->GetState() == State && Rows[1]->GetState() == State;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsDoorsTest, "TypicalShooter.StateIndicators.Doors", ShootingTest::Flags)
bool FStateIndicatorsDoorsTest::RunTest(const FString& Parameters)
{
	using namespace StateIndicatorsDoorsTest;
	using S = EStateIndicator;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;

	ALevelDoor* Arena = SpawnDoor(World, ELevelDoorState::Arena);
	TestTrue(TEXT("Arena door outside the fight: working on both sides"), Shows(*Arena, S::Working));
	const TArray<UStateIndicatorComponent*> Rows = Arena->GetIndicators();
	if (Rows.Num() == 2)
	{
		const FVector Front = Rows[0]->GetRelativeLocation();
		const FVector Back = Rows[1]->GetRelativeLocation();
		TestTrue(TEXT("The rows face both sides of the doorway"), Front.X * Back.X < 0.f);
		TestTrue(TEXT("Above the doorway"), Front.Z > Arena->Size.Y && Back.Z > Arena->Size.Y);
	}
	Arena->SetArenaLocked(true);
	TestTrue(TEXT("Arena door during the fight"), Shows(*Arena, S::Fight));
	Arena->SetArenaLocked(false);
	TestTrue(TEXT("Arena door after the fight"), Shows(*Arena, S::Working));

	ALevelDoor* Mechanism = SpawnDoor(World, ELevelDoorState::Mechanism);
	TestTrue(TEXT("Sealed mechanism door: no power"), Shows(*Mechanism, S::NoPower));
	Mechanism->Unseal();
	TestTrue(TEXT("Unsealed: working"), Shows(*Mechanism, S::Working));

	TestTrue(TEXT("Broken door"), Shows(*SpawnDoor(World, ELevelDoorState::Broken), S::Broken));
	TestTrue(TEXT("Open doorway: none"), Shows(*SpawnDoor(World, ELevelDoorState::Open), S::Hidden));
	TestTrue(TEXT("Reward room wall: no power"), Shows(*SpawnDoor(World, ELevelDoorState::RewardRoomWall), S::NoPower));

	ALevelExit* Exit = World.SpawnActor<ALevelExit>();
	const UStateIndicatorComponent* ExitRow = Exit->GetIndicator();
	TestTrue(TEXT("A ready exit: working"), ExitRow && ExitRow->GetState() == S::Working);
	TestTrue(TEXT("The exit row is on the inner side, above the door"),
		ExitRow && ExitRow->GetRelativeLocation().X < 0.f && ExitRow->GetRelativeLocation().Z > Exit->DoorSize.Y);
	Exit->GetStates()->SetFight(true);
	TestTrue(TEXT("An exit in a fight"), ExitRow && ExitRow->GetState() == S::Fight);
	return true;
}

#endif
