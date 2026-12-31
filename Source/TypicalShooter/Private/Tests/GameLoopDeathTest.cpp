// Tests for a player's death in a run (GameLoop R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/GameLoopPlayerFixture.h"
#include "TypicalShooterCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopDeathPlayerDiesTest, "TypicalShooter.GameLoop.Death.PlayerDies", ShootingTest::Flags)
bool FGameLoopDeathPlayerDiesTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopPlayerFixture;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F);
	P.Life->SetMortal(true);
	P.Hit(80.f);
	TestTrue(TEXT("Depleted health kills a mortal player"), P.Life->IsDead());
	TestEqual(TEXT("Died once"), *P.Died, 1);
	F.Tick(0.1f);
	TestEqual(TEXT("No refill after death"), P.Value(), 0.f);
	P.Life->Die();
	TestEqual(TEXT("Dying again does nothing"), *P.Died, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopDeathImmortalRefillsTest, "TypicalShooter.GameLoop.Death.ImmortalRefills", ShootingTest::Flags)
bool FGameLoopDeathImmortalRefillsTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopPlayerFixture;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F);
	P.Hit(80.f);
	F.Tick(0.1f);
	TestFalse(TEXT("Not mortal: no death"), P.Life->IsDead());
	TestEqual(TEXT("Not mortal: refilled"), P.Value(), 50.f);

	P.Life->SetMortal(true);
	P.Life->SetMortal(false);
	P.Hit(80.f);
	F.Tick(0.1f);
	TestFalse(TEXT("Mortal again off: no death"), P.Life->IsDead());
	TestEqual(TEXT("Mortal again off: refilled"), P.Value(), 50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopDeathCharacterHasLifeTest, "TypicalShooter.GameLoop.Death.CharacterHasLife", ShootingTest::Flags)
bool FGameLoopDeathCharacterHasLifeTest::RunTest(const FString& Parameters)
{
	// The class is abstract: look at its default object's subobject.
	const UPlayerLifeComponent* Life = Cast<UPlayerLifeComponent>(
		GetMutableDefault<ATypicalShooterCharacter>()->GetDefaultSubobjectByName(TEXT("Life")));
	if (TestNotNull(TEXT("The player character has a life component"), Life))
	{
		TestFalse(TEXT("Not mortal by default"), Life->IsMortal());
	}
	return true;
}

#endif
