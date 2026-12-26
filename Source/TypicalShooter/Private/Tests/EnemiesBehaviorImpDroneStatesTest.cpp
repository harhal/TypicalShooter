// Runs the imp drone's own tree ST_Enemy_ImpDrone (enemy behaviour trees R3, R8, R9): it sneaks, takes off once the player is
// close and never lands again, dashes in a state of its own; a stagger calls a hovering dash off, a started one goes on.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyImpDrone.h"
#include "Tests/EnemyTypeTreeFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorImpDroneStatesTest, "TypicalShooter.Enemies.Behavior.ImpDroneStates", ShootingTest::Flags)
bool FEnemiesBehaviorImpDroneStatesTest::RunTest(const FString& Parameters)
{
	EnemyTypeTree::FRunning R(EnemyTypesTestContent::ImpDrone);
	const TWeakObjectPtr<AEnemyImpDrone> Drone = Cast<AEnemyImpDrone>(R.Enemy);
	if (!TestTrue(TEXT("A drone"), Drone.IsValid()) || !TestNotNull(TEXT("An AI controller"), R.Controller)
		|| !TestNotNull(TEXT("It can take off"), Drone->GetAbilities()->Find(EnemyTags::Ability_TakeOff)))
	{
		return false;
	}
	const float NoticeDistance = Drone->GetAbilities()->Find(EnemyTags::Ability_TakeOff)->Range;
	R.SpawnPlayer(NoticeDistance + 1500.f);
	TestTrue(FString::Printf(TEXT("Sneaks (%s)"), *R.States()), R.Reaches(TEXT("Stealth"), 0.5f));
	R.F.Tick(0.3f);
	TestTrue(TEXT("... while the player is far"), R.InState(TEXT("Stealth")) && Drone->GetMode() == EImpDroneMode::Stealth);
	R.Player->SetActorLocation(Drone->GetActorLocation() + FVector(NoticeDistance - 100.f, 0.f, 40.f));
	TestTrue(FString::Printf(TEXT("Close: flies (%s)"), *R.States()), R.Reaches(TEXT("Fly"), 1.f) && Drone->GetMode() == EImpDroneMode::Active);

	TestTrue(FString::Printf(TEXT("Dashes (%s)"), *R.States()), R.Reaches(TEXT("Dash"), 6.f) && Drone->GetMode() == EImpDroneMode::Dash);
	R.Stagger();
	TestTrue(FString::Printf(TEXT("Staggered while it hovers (%s)"), *R.States()), R.Reaches(TEXT("Staggered"), 0.2f));
	TestTrue(TEXT("Not dashing"), Drone->GetMode() == EImpDroneMode::Active);
	TestTrue(TEXT("Flies on, never back to stealth"), R.Reaches(TEXT("Fly"), 3.f));

	TestTrue(TEXT("Dashes again"), R.Reaches(TEXT("Dash"), 6.f));
	for (float Time = 0.f; Time < 3.f && Drone.IsValid() && !Drone->IsDead(); Time += 1.f / 60.f)
	{
		R.F.Tick(1.f / 60.f);
	}
	TestTrue(TEXT("Blown up at the end"), !Drone.IsValid() || Drone->IsDead());
	return true;
}

#endif
