// The rules of the leech (BloodAndLeech R5-R10) without its tree: what it is after, drinking, the bite and what breaks it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyDirectorSubsystem.h"
#include "Tests/LeechTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechDrinksTest, "TypicalShooter.Leech.DrinksPuddles", ShootingTest::Flags)
bool FLeechDrinksTest::RunTest(const FString& Parameters)
{
	LeechTest::FScene S;
	S.F.Tick(0.5f); // lands
	S.SpawnPlayer(FVector(-500.0, 0.0, 0.0));
	TestNull(TEXT("No blood: after nobody, the player neither"), S.Leech->ChooseTarget());
	S.Blood().Spill(FVector(900.0, 0.0, 50.0), 1.f);
	S.Blood().Spill(FVector(100.0, 0.0, 50.0), 0.6f);
	const AActor* Near = S.Leech->ChooseTarget();
	TestTrue(TEXT("After the nearest puddle"), Near && Near->GetActorLocation().Equals(FVector(100.0, 0.0, 0.0), 1.0));
	TestTrue(TEXT("Drinks it"), S.Use(EnemyTags::Ability_Drink));
	S.F.Tick(0.3f);
	TestEqual(TEXT("It takes time"), S.InTank(), 0.f);
	S.F.Tick(0.4f);
	TestEqual(TEXT("The blood is in the tank"), S.InTank(), 0.6f, 0.001f);
	TestEqual(TEXT("The puddle is gone, the far one lies"), S.Blood().GetPuddles().Num(), 1);
	TestFalse(TEXT("The far one is out of reach"), S.Use(EnemyTags::Ability_Drink));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechLeavesRestTest, "TypicalShooter.Leech.DrinksWhatFits", ShootingTest::Flags)
bool FLeechLeavesRestTest::RunTest(const FString& Parameters)
{
	const LeechTest::FScene S;
	S.F.Tick(0.5f);
	S.Leech->GetTank()->Add(1.5f);
	S.Blood().Spill(FVector(100.0, 0.0, 50.0), 1.f);
	TestTrue(TEXT("Drinks"), S.Use(EnemyTags::Ability_Drink));
	S.F.Tick(0.7f);
	TestTrue(TEXT("The tank is full"), S.Leech->GetTank()->IsFull());
	TestEqual(TEXT("The rest lies"), S.OnFloor(), 0.5f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechSkipsTest, "TypicalShooter.Leech.SkipsUnreachable", ShootingTest::Flags)
bool FLeechSkipsTest::RunTest(const FString& Parameters)
{
	const LeechTest::FScene S;
	S.Blood().Spill(FVector(100.0, 0.0, 50.0), 1.f);
	S.Blood().Spill(FVector(900.0, 0.0, 50.0), 1.f);
	const AActor* Near = S.Leech->ChooseTarget();
	if (!TestNotNull(TEXT("After a puddle"), Near))
	{
		return false;
	}
	S.Leech->SkipTarget(*Near);
	const AActor* Next = S.Leech->ChooseTarget();
	TestTrue(TEXT("No way to it: after the next one"), Next && Next != Near);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechNotInGroupTest, "TypicalShooter.Leech.NotInGroup", ShootingTest::Flags)
bool FLeechNotInGroupTest::RunTest(const FString& Parameters)
{
	const LeechTest::FScene S;
	const UEnemyDirectorSubsystem* Director = S.F.World->GetSubsystem<UEnemyDirectorSubsystem>();
	TestFalse(TEXT("The group does not know it"), Director->GetEnemies().Contains(S.Leech));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechBitesTest, "TypicalShooter.Leech.Bites", ShootingTest::Flags)
bool FLeechBitesTest::RunTest(const FString& Parameters)
{
	LeechTest::FScene S;
	S.F.Tick(0.5f);
	S.SpawnPlayer(FVector(400.0, 0.0, 0.0));
	TestFalse(TEXT("Leaves the player alone"), S.Use(EnemyTags::Ability_LeechBite));
	S.Shoot(1.f);
	TestTrue(TEXT("Shot: after the shooter"), S.Leech->ChooseTarget() == S.Player);
	TestTrue(TEXT("Attacks"), S.Use(EnemyTags::Ability_LeechBite));
	S.F.Tick(0.3f);
	TestFalse(TEXT("Crouches first"), S.Leech->IsHoldingOn());
	TestTrue(TEXT("Holds on"), S.Until([&S] { return S.Leech->IsHoldingOn(); }, 1.5f));
	TestTrue(TEXT("To the player"), S.Leech->GetAttachParentActor() == S.Player);
	TestEqual(TEXT("No bite yet"), S.PlayerHealth->GetHealth(), 1000.f);
	TestTrue(TEXT("Lets go"), S.Until([&S] { return !S.Leech->IsHoldingOn(); }, 1.f));
	TestNull(TEXT("Hangs on nobody"), S.Leech->GetAttachParentActor());
	TestEqual(TEXT("One bite"), S.PlayerHealth->GetHealth(), 1000.f - S.Scope.Rules->Prices.Bite, 0.01f);
	TestEqual(TEXT("A portion in the tank"), S.InTank(), 1.f, 0.001f);
	TestEqual(TEXT("Nothing on the floor"), S.OnFloor(), 0.f);
	S.F.Tick(1.f);
	TestNull(TEXT("It has had enough"), S.Leech->ChooseTarget());
	S.Shoot(1.f);
	TestTrue(TEXT("Shot again: attacks again"), S.Use(EnemyTags::Ability_LeechBite));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechForgetsTest, "TypicalShooter.Leech.ForgetsShot", ShootingTest::Flags)
bool FLeechForgetsTest::RunTest(const FString& Parameters)
{
	LeechTest::FScene S;
	S.SpawnPlayer(FVector(3000.0, 0.0, 0.0));
	S.Shoot(1.f);
	TestTrue(TEXT("After the shooter"), S.Leech->ChooseTarget() == S.Player);
	S.F.Tick(S.Leech->ProvokedTime + 0.1f);
	TestNull(TEXT("Not for ever"), S.Leech->ChooseTarget());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechShotOffTest, "TypicalShooter.Leech.ShotOff", ShootingTest::Flags)
bool FLeechShotOffTest::RunTest(const FString& Parameters)
{
	LeechTest::FScene S;
	S.F.Tick(0.5f);
	S.SpawnPlayer(FVector(400.0, 0.0, 0.0));
	S.Shoot(1.f);
	S.Use(EnemyTags::Ability_LeechBite);
	TestTrue(TEXT("Holds on"), S.Until([&S] { return S.Leech->IsHoldingOn(); }, 2.f));
	S.Shoot(30.f);
	TestFalse(TEXT("Shot off"), S.Leech->IsHoldingOn());
	TestNull(TEXT("Hangs on nobody"), S.Leech->GetAttachParentActor());
	S.F.Tick(0.7f);
	TestEqual(TEXT("It did not bite"), S.PlayerHealth->GetHealth(), 1000.f);
	TestEqual(TEXT("Nothing in the tank"), S.InTank(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechSpillsTest, "TypicalShooter.Leech.SpillsWhenKilled", ShootingTest::Flags)
bool FLeechSpillsTest::RunTest(const FString& Parameters)
{
	const LeechTest::FScene S;
	S.Leech->GetTank()->Add(1.4f);
	EnemiesTest::Hit(S.Leech, 1000.f);
	TestTrue(TEXT("Dead"), S.Leech->IsDead());
	TestEqual(TEXT("All of the tank is on the floor"), S.OnFloor(), 1.4f, 0.001f);
	return true;
}

#endif
