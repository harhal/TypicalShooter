// The scavenger brings its cargo to a station (ServiceRobots R2, R15), without its tree: which one, going in, waiting for its turn.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/ScavengerTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerChoosesStationTest, "TypicalShooter.ServiceRobots.Scavenger.Station.NearestFree", ShootingTest::Flags)
bool FScavengerChoosesStationTest::RunTest(const FString& Parameters)
{
	const ScavengerTest::FScene S;
	AEnemyScavenger& First = S.AddScavenger(FVector::ZeroVector, 2.f);
	TestNull(TEXT("No station: after nothing"), First.ChooseTarget());
	ARecyclingStation& Far = S.AddStation(FVector(2000.0, 0.0, 0.0));
	ARecyclingStation& Near = S.AddStation(FVector(1000.0, 0.0, 0.0));
	TestNull(TEXT("An empty one goes to no station"), S.AddScavenger(FVector(0.0, 900.0, 0.0), 0.f).ChooseTarget());
	TestTrue(TEXT("To the nearest"), First.ChooseTarget() == &Near);

	AEnemyScavenger& Second = S.AddScavenger(FVector(0.0, 300.0, 0.0), 1.f);
	TestTrue(TEXT("The next one to the other station"), Second.ChooseTarget() == &Far);
	AEnemyScavenger& Third = S.AddScavenger(FVector(0.0, -300.0, 0.0), 1.f);
	TestTrue(TEXT("All are taken: near the nearest"), Third.ChooseTarget() == &Near);
	TestFalse(TEXT("... which is not its own"), Third.GetService()->HasClaimed(&Near));
	Third.SetActorLocation(Near.GetApproach() + FVector(0.0, 300.0, 100.0));
	TestNull(TEXT("... and there it waits"), Third.ChooseTarget());

	EnemiesTest::Hit(&First, 10000.f);
	TestTrue(TEXT("The first is dead: its turn"), Third.ChooseTarget() == &Near && Third.GetService()->HasClaimed(&Near));
	Far.Destroy();
	TestTrue(TEXT("A station is gone: the second has to wait"), Second.ChooseTarget() == &Near && !Second.GetService()->HasClaimed(&Near));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerShutOffTest, "TypicalShooter.ServiceRobots.Scavenger.Station.NoWayYet", ShootingTest::Flags)
bool FScavengerShutOffTest::RunTest(const FString& Parameters)
{
	const ScavengerTest::FScene S;
	AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 2.f);
	ARecyclingStation& Far = S.AddStation(FVector(2000.0, 0.0, 0.0));
	ARecyclingStation& Near = S.AddStation(FVector(1000.0, 0.0, 0.0));
	TestTrue(TEXT("To the nearest"), Robot.ChooseTarget() == &Near);
	Robot.SkipTarget(Near);
	TestFalse(TEXT("No way to it: it is free for others"), Robot.GetService()->HasClaimed(&Near));
	TestTrue(TEXT("... and the next one is tried"), Robot.ChooseTarget() == &Far);
	Robot.SkipTarget(Far);
	TestNull(TEXT("Shut in with no station: waits"), Robot.ChooseTarget());
	S.F.Tick(1.f);
	TestNull(TEXT("... for a while"), Robot.ChooseTarget());
	S.F.Tick(1.5f);
	TestTrue(TEXT("It keeps looking for the way"), Robot.ChooseTarget() == &Near);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerDocksTest, "TypicalShooter.ServiceRobots.Scavenger.Station.GoesInBackwards", ShootingTest::Flags)
bool FScavengerDocksTest::RunTest(const FString& Parameters)
{
	const ScavengerTest::FScene S;
	ARecyclingStation& Station = S.AddStation(FVector(1000.0, 0.0, 0.0));
	AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 2.f);
	const TWeakObjectPtr<AEnemyScavenger> Alive = &Robot;
	S.F.Tick(0.5f);
	TestFalse(TEXT("It is too far away"), S.Use(Robot, EnemyTags::Ability_Dock));
	Robot.SetActorLocation(FVector(750.0, 0.0, Robot.GetActorLocation().Z));
	TestTrue(TEXT("In front of it: goes in"), S.Use(Robot, EnemyTags::Ability_Dock));
	TestTrue(TEXT("Turns first"), Robot.GetService()->GetDockPhase() == EDockPhase::Turning);
	S.F.Tick(0.6f);
	TestTrue(TEXT("Its back is to the bay"), Robot.GetService()->GetDockPhase() == EDockPhase::Entering && Robot.GetActorForwardVector().X < -0.99);
	S.F.Tick(0.3f);
	TestTrue(TEXT("It is on its way"), FMath::IsWithin(Robot.GetActorLocation().X, 820.0, 980.0) && Station.IsFree());
	S.F.Tick(0.8f);
	TestTrue(TEXT("Inside"), Robot.GetService()->GetDockPhase() == EDockPhase::Inside && FVector::Dist2D(Robot.GetActorLocation(), Station.GetActorLocation()) < 1.0);
	TestTrue(TEXT("The station works"), !Station.IsFree() && Robot.GetCargo()->IsEmpty());
	EnemiesTest::Hit(&Robot, 10000.f);
	TestFalse(TEXT("Nobody kills it there"), Robot.IsDead());
	TestTrue(TEXT("Then it is gone"), S.Until([&Alive, &Station] { return !Alive.IsValid() && Station.IsFree(); }, 2.5f));
	TestEqual(TEXT("... and two chrome are in the tray"), Station.GetTray()->GetPlacedItems().IsEmpty() ? 0 : Station.GetTray()->GetPlacedItems()[0].Key->GetItemCount(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerDockBrokenTest, "TypicalShooter.ServiceRobots.Scavenger.Station.KilledOnTheWay", ShootingTest::Flags)
bool FScavengerDockBrokenTest::RunTest(const FString& Parameters)
{
	const ScavengerTest::FScene S;
	ARecyclingStation& Station = S.AddStation(FVector(1000.0, 0.0, 0.0));
	AEnemyScavenger& Robot = S.AddScavenger(FVector(800.0, 0.0, 0.0), 2.f);
	S.F.Tick(0.5f);
	TestTrue(TEXT("Goes in"), S.Use(Robot, EnemyTags::Ability_Dock));
	S.F.Tick(0.8f);
	EnemiesTest::Hit(&Robot, 10000.f);
	S.F.Tick(1.f);
	TestTrue(TEXT("The station stays free"), Station.IsFree() && Station.GetRunsLeft() == 2);
	AEnemyScavenger& Next = S.AddScavenger(FVector::ZeroVector, 1.f);
	TestTrue(TEXT("... for the next one"), Next.ChooseTarget() == &Station && Next.GetService()->HasClaimed(&Station));
	return true;
}

#endif
