// A recycling station (ServiceRobots R2-R5a): whom it takes, what waits in its tray, when it locks.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/RecyclingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecyclingStationAbsorbsTest, "TypicalShooter.Recycling.Station.AbsorbsTheRobot", ShootingTest::Flags)
bool FRecyclingStationAbsorbsTest::RunTest(const FString& Parameters)
{
	const RecyclingTest::FScene Scene;
	UCargoComponent& Robot = Scene.MakeRobot();
	Robot.Add(RecyclingTags::Cargo_Scrap, 2.f);
	Robot.Add(RecyclingTags::Cargo_Bone, 1.f);
	const TWeakObjectPtr<AActor> Actor = Robot.GetOwner();

	TestTrue(TEXT("It takes a robot with cargo"), Scene.Station->Accepts(Robot) && Scene.Station->Absorb(*Actor));
	TestFalse(TEXT("The bay is taken"), Scene.Station->IsFree());
	TestTrue(TEXT("The cargo is the station's"), Robot.IsEmpty());
	Scene.F.Tick(1.f);
	TestTrue(TEXT("The robot is still inside"), Actor.IsValid());
	TestEqual(TEXT("Nothing is ready yet"), Scene.CountInTray(TEXT("Chrome")), 0);
	Scene.F.Tick(1.2f);
	TestTrue(TEXT("Processed: the bay is free"), Scene.Station->IsFree());
	TestFalse(TEXT("The robot is gone"), Actor.IsValid());
	TestEqual(TEXT("Its piles wait in the tray as chrome"), Scene.CountInTray(TEXT("Chrome")), 2);
	TestEqual(TEXT("... and its bone"), Scene.CountInTray(TEXT("Bone")), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecyclingStationRefusesTest, "TypicalShooter.Recycling.Station.RefusesWhatDoesNotFit", ShootingTest::Flags)
bool FRecyclingStationRefusesTest::RunTest(const FString& Parameters)
{
	const RecyclingTest::FScene Scene;
	UCargoComponent& Empty = Scene.MakeRobot();
	TestFalse(TEXT("An empty robot"), Scene.Station->Accepts(Empty) || Scene.Station->Absorb(*Empty.GetOwner()));
	UCargoComponent& Foreign = Scene.MakeRobot(FGameplayTag());
	Foreign.Add(RecyclingTags::Cargo_Scrap, 1.f);
	TestFalse(TEXT("Another shape"), Scene.Station->Accepts(Foreign) || Scene.Station->Absorb(*Foreign.GetOwner()));
	TestFalse(TEXT("No robot at all"), Scene.Station->Absorb(*Scene.F.World->SpawnActor<AActor>()));

	UCargoComponent& First = Scene.MakeRobot();
	UCargoComponent& Second = Scene.MakeRobot();
	First.Add(RecyclingTags::Cargo_Scrap, 1.f);
	Second.Add(RecyclingTags::Cargo_Scrap, 1.f);
	TestTrue(TEXT("The first goes in"), Scene.Station->Absorb(*First.GetOwner()));
	TestTrue(TEXT("It takes the second, but not now"), Scene.Station->Accepts(Second) && !Scene.Station->Absorb(*Second.GetOwner()));
	TestEqual(TEXT("... who keeps the cargo"), Second.GetAmount(), 1.f);
	Scene.F.Tick(2.1f);
	TestTrue(TEXT("Then it is the second's turn"), Scene.Station->Absorb(*Second.GetOwner()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecyclingStationLocksTest, "TypicalShooter.Recycling.Station.LocksAndWorksOn", ShootingTest::Flags)
bool FRecyclingStationLocksTest::RunTest(const FString& Parameters)
{
	const RecyclingTest::FScene Scene;
	TestEqual(TEXT("Robots until it locks"), Scene.Station->GetRunsLeft(), 2);
	TestTrue(TEXT("Half a pile goes in"), Scene.Recycle(0.5f));
	TestTrue(TEXT("It makes nothing yet"), Scene.CountInTray(TEXT("Chrome")) == 0 && Scene.Station->GetRunsLeft() == 1);
	Scene.Recycle(0.5f);
	TestTrue(TEXT("The next half makes a chrome"), Scene.CountInTray(TEXT("Chrome")) == 1);
	TestTrue(TEXT("No robot can be called now"), Scene.Station->IsLocked());
	TestTrue(TEXT("It still processes"), Scene.Recycle(3.f));
	TestTrue(TEXT("... and gives"), Scene.CountInTray(TEXT("Chrome")) == 4 && Scene.Station->GetRunsLeft() == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRecyclingStationTrayTest, "TypicalShooter.Recycling.Station.FullTrayLosesNothing", ShootingTest::Flags)
bool FRecyclingStationTrayTest::RunTest(const FString& Parameters)
{
	// One cell.
	const RecyclingTest::FScene Scene(0);
	UCargoComponent& Robot = Scene.MakeRobot();
	Robot.Add(RecyclingTags::Cargo_Scrap, 2.f);
	Robot.Add(RecyclingTags::Cargo_Bone, 1.f);
	Scene.Station->Absorb(*Robot.GetOwner());
	Scene.F.Tick(2.1f);
	TestTrue(TEXT("The chrome takes all the room"), Scene.CountInTray(TEXT("Chrome")) == 2 && Scene.CountInTray(TEXT("Bone")) == 0);
	if (AItemsContainer* Tray = Scene.Station->GetTray(); TestTrue(TEXT("There is something to take"), Tray && Tray->GetPlacedItems().Num() == 1))
	{
		Tray->InventoryComponent->RemoveItem(Tray->GetPlacedItems()[0].Key);
		Scene.F.Tick(0.1f);
	}
	TestEqual(TEXT("It is taken: the bone comes out"), Scene.CountInTray(TEXT("Bone")), 1);
	return true;
}

#endif
