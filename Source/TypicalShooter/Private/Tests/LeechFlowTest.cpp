// The real leech, BP_Enemy_Leech with its tree and abilities (BloodAndLeech R5-R7): it creeps to blood, drinks until full,
// wanders, answers a shot. Rules only, no numbers of the assets.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyAIController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/LeechTestFixture.h"

namespace LeechFlowTest
{
	UClass* LeechClass() { return EnemyTypesTestContent::LoadTypeClass(TEXT("Leech")); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechCreepsTest, "TypicalShooter.Leech.CreepsToBlood", ShootingTest::Flags)
bool FLeechCreepsTest::RunTest(const FString& Parameters)
{
	UClass* Class = LeechFlowTest::LeechClass();
	if (!TestNotNull(TEXT("BP_Enemy_Leech"), Class))
	{
		return false;
	}
	const LeechTest::FScene S(Class);
	TestTrue(TEXT("No blood: wanders"), S.Until([&S] { return S.InState(TEXT("Wander")); }, 1.f));
	S.Blood().Spill(FVector(400.0, 0.0, 50.0), 0.5f);
	TestTrue(TEXT("Goes to the blood"), S.Until([&S] { return S.InState(TEXT("Approach")); }, 1.f));
	TestTrue(TEXT("Drinks it"), S.Until([&S] { return S.InState(TEXT("Drink")); }, 15.f));
	TestTrue(TEXT("The blood is in the tank"), S.Until([&S] { return S.InTank() > 0.f; }, 10.f));
	TestEqual(TEXT("None on the floor"), S.OnFloor(), 0.f);
	TestTrue(TEXT("Wanders again"), S.Until([&S] { return S.InState(TEXT("Wander")); }, 1.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechFullTest, "TypicalShooter.Leech.FullOneWanders", ShootingTest::Flags)
bool FLeechFullTest::RunTest(const FString& Parameters)
{
	UClass* Class = LeechFlowTest::LeechClass();
	if (!TestNotNull(TEXT("BP_Enemy_Leech"), Class))
	{
		return false;
	}
	LeechTest::FScene S(Class);
	S.SpawnPlayer(FVector(300.0, 0.0, 0.0));
	const float Speed = S.Leech->GetCharacterMovement()->MaxWalkSpeed;
	S.Leech->GetTank()->Add(S.Leech->GetTank()->Capacity);
	S.Blood().Spill(FVector(200.0, 0.0, 50.0), 1.f);
	S.Shoot(1.f);
	TestTrue(TEXT("Slower"), S.Leech->GetCharacterMovement()->MaxWalkSpeed < Speed);
	const FVector Start = S.Leech->GetActorLocation();
	TestTrue(TEXT("Wanders about"), S.Until([&S, &Start] { return FVector::Dist2D(S.Leech->GetActorLocation(), Start) > 50.0; }, 15.f));
	TestTrue(TEXT("Neither blood nor the shooter interest it"), S.InState(TEXT("Wander")) && S.OnFloor() == 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechAnswersTest, "TypicalShooter.Leech.AnswersShot", ShootingTest::Flags)
bool FLeechAnswersTest::RunTest(const FString& Parameters)
{
	UClass* Class = LeechFlowTest::LeechClass();
	if (!TestNotNull(TEXT("BP_Enemy_Leech"), Class))
	{
		return false;
	}
	LeechTest::FScene S(Class);
	S.SpawnPlayer(FVector(900.0, 0.0, 0.0));
	S.F.Tick(1.f);
	S.Shoot(1.f);
	TestTrue(TEXT("Attacks the shooter"), S.Until([&S] { return S.InState(TEXT("Bite")); }, 10.f));
	TestTrue(TEXT("Bites"), S.Until([&S] { return S.InTank() > 0.f; }, 10.f));
	TestTrue(TEXT("The player lost health"), S.PlayerHealth->GetHealth() < 1000.f);
	TestTrue(TEXT("Then leaves them alone"), S.Until([&S] { return S.InState(TEXT("Wander")); }, 1.f));
	S.Shoot(S.Leech->GetHealth()->GetMaxHealth() * 0.6f);
	TestTrue(TEXT("A strong hit staggers it"), S.Until([&S] { return S.InState(TEXT("Staggered")); }, 0.5f));
	return true;
}

#endif
