// The imp drone as authored, stunned in the air (push and stun R10): it falls, lies there and takes off again; a push that throws
// it up does not leave it on the ground; a dash already begun ends in the blast as ever.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/EnemyTypeTreeFixture.h"
#include "Tests/PushTestHits.h"

namespace PushStunDroneTest
{
	double HeightOf(const AEnemyImpDrone& Drone)
	{
		return Drone.GetActorLocation().Z - Drone.GetSimpleCollisionHalfHeight();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunDroneTest, "TypicalShooter.Push.Stun.GroundsTheDrone", ShootingTest::Flags)
bool FPushStunDroneTest::RunTest(const FString& Parameters)
{
	using namespace PushStunDroneTest;
	EnemyTypeTree::FRunning R(EnemyTypesTestContent::ImpDrone);
	const TWeakObjectPtr<AEnemyImpDrone> Drone = Cast<AEnemyImpDrone>(R.Enemy);
	R.SpawnPlayer(600.f);
	if (!TestTrue(TEXT("It flies"), Drone.IsValid() && R.Reaches(TEXT("Fly"), 2.f)))
	{
		return false;
	}
	R.Player->SetActorLocation(FVector(3000.0, 0.0, 100.0)); // too far for a dash
	R.F.Tick(1.f);
	TestTrue(FString::Printf(TEXT("... above the floor (%.0f)"), HeightOf(*Drone)), HeightOf(*Drone) > 60.0);

	PushTest::Stun(*Drone);
	R.F.Tick(1.5f);
	const FVector Lies = Drone->GetActorLocation();
	if (!TestTrue(FString::Printf(TEXT("Stunned it lies on the floor (%.0f)"), HeightOf(*Drone)), Drone->GetStagger()->IsStunned() && HeightOf(*Drone) < 5.0))
	{
		return false; // in the air it would dash and blow up
	}
	R.F.Tick(Drone->GetPushable()->Settings.StunDuration - 1.7f);
	TestTrue(TEXT("... and does not move"), Drone->GetStagger()->IsStunned() && Drone->GetActorLocation().Equals(Lies, 1.0));
	R.F.Tick(1.5f);
	TestTrue(FString::Printf(TEXT("Then it is in the air again (%.0f)"), HeightOf(*Drone)), !Drone->IsStaggered() && HeightOf(*Drone) > 60.0);
	TestTrue(TEXT("... flying"), Drone->GetCharacterMovement()->IsFlying() && R.InState(TEXT("Fly")));

	FPush Push;
	Push.Direction = FVector::RightVector;
	Push.Strength = 300.f;
	Push.Lift = 400.f;
	Push.ApplyTo(*Drone);
	R.F.Tick(1.5f);
	TestTrue(TEXT("Thrown up by a push, it flies on"), Drone->GetCharacterMovement()->IsFlying() && HeightOf(*Drone) > 60.0);

	R.Player->SetActorLocation(Drone->GetActorLocation() + FVector(350.0, 0.0, 0.0));
	if (!TestTrue(TEXT("It dashes"), R.Reaches(TEXT("Dash"), 6.f)))
	{
		return false;
	}
	for (float Time = 0.f; Time < 3.f && Drone->GetTelegraph()->GetKind() == EEnemyTelegraphKind::WindUp; Time += 1.f / 60.f)
	{
		R.F.Tick(1.f / 60.f);
	}
	R.F.Tick(0.1f);
	PushTest::Stun(*Drone);
	TestTrue(TEXT("Stunned in the dash: it goes on"), Drone->GetStagger()->IsStunned() && Drone->GetMode() == EImpDroneMode::Dash);
	R.F.Tick(0.1f);
	TestTrue(TEXT("... in the air"), !Drone.IsValid() || Drone->GetCharacterMovement()->IsFlying());
	for (float Time = 0.f; Time < 3.f && Drone.IsValid() && !Drone->IsDead(); Time += 1.f / 60.f)
	{
		R.F.Tick(1.f / 60.f);
	}
	TestTrue(TEXT("... to the blast"), !Drone.IsValid() || Drone->IsDead());
	return true;
}

#endif
