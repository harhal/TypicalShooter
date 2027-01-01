// A push on a player (push and stun R18): taken whole and never a stun; one strong enough knocks the thing out of the hands.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Carry/HandsComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/Push.h"
#include "Push/PushSettings.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/NeoPlasmaTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushHandsTest, "TypicalShooter.Push.KnocksThingsOutOfHands", ShootingTest::Flags)
bool FPushHandsTest::RunTest(const FString& Parameters)
{
	const UPushSettings* Settings = GetDefault<UPushSettings>();
	if (!TestTrue(TEXT("The project says how strong a push has to be"), Settings->KnockOutStrength > 0.f))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	ACharacter* Player = F.World->SpawnActor<ACharacter>(FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
	Player->GetCharacterMovement()->bRunPhysicsWithNoController = true;
	Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	UHandsComponent* Hands = NewObject<UHandsComponent>(Player);
	Hands->HoldOffset = FVector(60.0, 0.0, 0.0);
	Hands->RegisterComponent();
	AActor* Core = NeoPlasmaTest::Drop(F, FVector(0.0, 300.0, 10.0));
	TestTrue(TEXT("The player carries a core"), Hands->Take(Core));
	F.Tick(0.2f);

	FPush Push;
	Push.Direction = -FVector::RightVector;
	Push.Strength = 0.9f * Settings->KnockOutStrength;
	Push.Stun = 100000.f;
	Push.ApplyTo(*Player);
	TestTrue(TEXT("A weaker push leaves it in the hands"), Hands->IsFull());
	F.Tick(Settings->Rules.PushDuration + 0.1f);
	TestEqual(TEXT("... and is taken whole"), -Player->GetActorLocation().Y, double(Push.Strength * Settings->Rules.PushDuration / 2.f), 10.0);

	Push.Strength = Settings->KnockOutStrength;
	Push.ApplyTo(*Player);
	TestFalse(TEXT("A strong one knocks it out"), Hands->IsFull());
	TestTrue(TEXT("The core is on its own"), IsValid(Core) && !Core->GetAttachParentActor());
	return true;
}

#endif
