// An office worker somebody else drives (TieParasite R5): over a step, not through a wall, and no obstacle for its own way.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "OfficeWorkers/OfficeWorkerDriveComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/OfficeWorkersTestActor.h"

namespace OfficeWorkersDriveTest
{
	void SpawnBox(const ShootingTest::FWorldFixture& F, const FVector& Centre, const FVector& Extent)
	{
		AActor* Box = EnemiesTest::SpawnFloor(F, Extent);
		Box->SetActorLocation(Centre);
	}

	FOfficeWorkerGait Gait()
	{
		FOfficeWorkerGait Gait;
		Gait.Speed = 200.f;
		Gait.TurnSpeed = 360.f;
		Gait.StopWithin = 20.f;
		Gait.StepHeight = 40.f;
		Gait.RepathTime = 0.5f;
		return Gait;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersDriveTest, "TypicalShooter.OfficeWorkers.Actor.WalksWhenDriven", ShootingTest::Flags)
bool FOfficeWorkersDriveTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	OfficeWorkersDriveTest::SpawnBox(F, FVector(300.0, 0.0, 10.0), FVector(100.0, 200.0, 10.0));
	const double HalfHeight = GetDefault<AOfficeWorker>(OfficeWorkersTest::LoadWorkerClass())->GetSimpleCollisionHalfHeight();
	AOfficeWorker* Worker = OfficeWorkersTest::Spawn(*F.World, FVector(0.0, 0.0, HalfHeight + 1.0));
	AActor* Goal = OfficeWorkersTest::Spawn(*F.World, FVector(600.0, 0.0, HalfHeight + 1.0));
	Goal->SetActorEnableCollision(false);

	UOfficeWorkerDriveComponent* Drive = UOfficeWorkerDriveComponent::TakeOver(*Worker);
	if (!TestNotNull(TEXT("Taken over"), Drive))
	{
		return false;
	}
	TestNull(TEXT("Only one drives"), UOfficeWorkerDriveComponent::TakeOver(*Worker));
	TestFalse(TEXT("It does not cut off its own way"), Worker->GetRootComponent()->CanEverAffectNavigation());
	Drive->WalkTo(*Goal, OfficeWorkersDriveTest::Gait());
	F.Tick(1.5f);
	TestEqual(TEXT("Up the step"), Worker->GetActorLocation().Z, HalfHeight + 20.0, 4.0);
	F.Tick(2.f);
	TestEqual(TEXT("Down again and there"), FVector::Dist2D(Worker->GetActorLocation(), Goal->GetActorLocation()), 20.0, 5.0);
	TestEqual(TEXT("On the floor"), Worker->GetActorLocation().Z, HalfHeight, 4.0);

	OfficeWorkersDriveTest::SpawnBox(F, FVector(900.0, 0.0, 100.0), FVector(20.0, 2000.0, 100.0));
	Goal->SetActorLocation(FVector(1200.0, 0.0, HalfHeight));
	F.Tick(3.f);
	TestTrue(TEXT("Not through a wall"), Worker->GetActorLocation().X < 880.0);
	TestTrue(TEXT("Looks where it goes"), FMath::Abs(Worker->GetActorRotation().Yaw) < 5.f);

	Drive->DestroyComponent();
	TestTrue(TEXT("Left alone: to be walked around again"), Worker->GetRootComponent()->CanEverAffectNavigation());
	return true;
}

#endif
