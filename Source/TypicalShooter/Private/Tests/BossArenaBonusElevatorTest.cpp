// Test for a bonus lift (BossArena R14): just one more exit, with a common arena door, its cab there from the start,
// no reward, puzzle or boss of its own.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BossArenaTestFixture.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/States/LevelStateComponent.h"

namespace BossArenaBonusElevatorTest
{
	/** With the card it leads on like the main exit, to a level of its own. No run: a run of one level would end here. */
	void CheckLeadsOn(FAutomationTestBase& Test)
	{
		const int32 Seed = 7;
		ShootingTest::FWorldFixture Fixture(true);
		ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*Fixture.World, nullptr, RunBuildTest::MakeBiome(), Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		if (!Test.TestFalse(TEXT("A level without a run has bonus lifts too"), Layout.BonusElevators.IsEmpty()))
		{
			return;
		}
		LevelParamsTest::TakeKeyCard(*Builder);
		const ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[2]; // after the entrance's and the main exit's
		const FVector InCab = Builder->GetGeometry().GetCellLocation(Layout.GetElevatorCell(Layout.BonusElevators[0].Block));
		Fixture.World->SpawnActor<ADefaultPawn>(InCab + FVector(0.f, 0.f, 90.f), FRotator::ZeroRotator);
		IPlayerInteractive::Execute_Interact(Builder->GetExits()[1], EInteractionType::Open);
		Fixture.Tick(0.05f);
		Test.TestTrue(TEXT("With the card the cab leaves"), Cab->IsRiding());
		Fixture.Tick(Cab->GetRideDuration() + 0.1f);
		Test.TestEqual(TEXT("The bonus lift leads on"), Builder->GetLevelNumber(), 1);
		Test.TestTrue(TEXT("Seed of exit 1, or the next one whose plan fits"), FMath::IsWithin(
			Layout.Seed - LevelSeeds::MakeLevelSeed(Seed, 1, 1), 0, ULevelGenSettings::Get().MaxAttempts));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaBonusElevatorTest, "TypicalShooter.BossArena.BonusElevator", RunBuildTest::Flags)
bool FBossArenaBonusElevatorTest::RunTest(const FString& Parameters)
{
	BossArenaTest::FBossLevel Level;
	const ALevelRoomsBuilder* Builder = Level.Builder;
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	if (!TestFalse(TEXT("A level with bonus lifts"), Layout.BonusElevators.IsEmpty()))
	{
		return false;
	}
	APawn* Player = Level.SpawnPlayer(Layout.GetElevatorCell(Layout.Entrance));
	for (int32 Index = 0; Index < Layout.BonusElevators.Num(); ++Index)
	{
		const FString What = FString::Printf(TEXT("Bonus lift %d: "), Index);
		const int32 Block = Layout.BonusElevators[Index].Block;
		TestFalse(What + TEXT("no reward inside"), Layout.Rewards.ContainsByPredicate(
			[&](const FLevelRewardSpot& Reward) { return Layout.GetBlockAt(Reward.Cell) == Block; }));

		const FLevelCell Cell = Layout.GetElevatorCell(Block);
		const ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[Index + 2]; // after the entrance's and the main exit's
		TestTrue(What + TEXT("its cab stands at the door"), Cab && !Cab->IsRiding() && FMath::IsNearlyZero(Cab->GetRideOffset())
			&& Cab->GetActorLocation().Equals(Builder->GetGeometry().GetCellLocation(Cell), 1.0));

		const int32 DoorIndex = Layout.GetDoorsOf(Block)[0];
		const ALevelDoor* Door = Builder->GetDoors()[DoorIndex];
		TestEqual(What + TEXT("a common arena door"), Layout.Doors[DoorIndex].State, ELevelDoorState::Arena);
		TestTrue(What + TEXT("nothing powers the door"), Door->GetStates()->CanUse() && Door->GetStates()->GetSources().IsEmpty());
		Player->SetActorLocation(FMath::Lerp(Level.In(Cell), Door->GetActorLocation(), 0.8));
		Level.Fixture.Tick(1.f);
		TestTrue(What + TEXT("it opens for who comes near"), Door->IsOpen());

		const TObjectPtr<ALevelArena>* Arena = Builder->GetArenas().FindByPredicate([&](const ALevelArena* Item)
		{
			return Item->Cells == Layout.Blocks[Layout.BonusElevators[Index].Arena].Cells;
		});
		TestTrue(What + TEXT("a fight of its arena seals the door and the exit"), Arena && (*Arena)->Doors.Contains(Door)
			&& (*Arena)->Objects.Contains(Builder->GetExits()[Index + 1]->GetStates()));
	}
	BossArenaBonusElevatorTest::CheckLeadsOn(*this);
	return true;
}

#endif
