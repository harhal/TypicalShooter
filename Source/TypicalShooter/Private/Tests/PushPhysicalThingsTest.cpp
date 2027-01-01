// A thing with physics takes a push whole, without a limit (push and stun R6); what cannot move stays. Ticking bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "NeoPlasma/NeoPlasmaCore.h"
#include "Push/Push.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/NeoPlasmaTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushMovesPhysicalThingsTest, "TypicalShooter.Push.MovesPhysicalThings", ShootingTest::Flags)
bool FPushMovesPhysicalThingsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AActor* Floor = EnemiesTest::SpawnFloor(F);
	ANeoPlasmaCore* Core = NeoPlasmaTest::Drop(F, FVector(0.f, 0.f, 50.f));
	if (!TestNotNull(TEXT("The core"), Core))
	{
		return false;
	}
	F.Tick(2.f); // lies still
	FPush Push;
	Push.Direction = FVector::RightVector;
	Push.Strength = 900.f;
	Push.Lift = 250.f;
	const FVector Start = Core->GetActorLocation();
	Push.ApplyTo(*Core);
	F.Tick(1.f / 60.f);
	const FVector Velocity = Core->GetVelocity();
	TestTrue(FString::Printf(TEXT("A core takes all of the push (%s)"), *Velocity.ToCompactString()), Velocity.Y > 800.0 && Velocity.Z > 200.0);
	F.Tick(0.3f);
	TestTrue(TEXT("... and flies away"), Core->GetActorLocation().Y - Start.Y > 150.0);

	Core->SetCarried(true);
	F.Tick(1.f / 60.f);
	const FVector Held = Core->GetActorLocation();
	Push.ApplyTo(*Core);
	Push.ApplyTo(*Floor);
	F.Tick(0.3f);
	TestTrue(TEXT("A core in the hands stays there"), Core->GetActorLocation().Equals(Held, 1.0));
	TestTrue(TEXT("The floor stays"), Floor->GetActorLocation().Equals(FVector(0.0, 0.0, Floor->GetActorLocation().Z), 0.1));
	return true;
}

#endif
