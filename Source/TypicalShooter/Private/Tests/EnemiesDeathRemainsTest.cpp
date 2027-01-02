// What is left of a killed enemy (Docs/Features/DeathEffects.md): who falls, who leaves a pile of scrap, how many of them lie.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Scrap/ScrapSettings.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/ScrapTestFixture.h"
#include "Tests/TestBodyDownListener.h"

namespace EnemiesDeathRemainsTest
{
	/** An enemy of that composition at Location, without a ragdoll; its body stays for 0.5 s. */
	AEnemyCharacter* Spawn(const ShootingTest::FWorldFixture& F, const EEnemyComposition Composition, const FVector& Location = FVector::ZeroVector)
	{
		AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, Location);
		Enemy->GetDeathRagdoll()->bRagdollOnDeath = false;
		Enemy->DeathLifeSpan = 0.5f;
		Enemy->GetDeath()->Composition = Composition;
		Enemy->GetDeath()->Scrap = 0.5f;
		return Enemy;
	}

	double FeetOf(const AEnemyCharacter& Enemy)
	{
		return Enemy.GetActorLocation().Z - Enemy.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}

	TArray<AScrapPile*> Piles(const ShootingTest::FWorldFixture& F)
	{
		return F.World->GetSubsystem<UScrapPileSubsystem>()->GetPiles();
	}

	void KillInTheAir(const ShootingTest::FWorldFixture& F, AEnemyCharacter& Enemy)
	{
		Enemy.GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		F.Tick(0.1f);
		EnemiesTest::Hit(&Enemy, 1000.f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathCompositionTest, "TypicalShooter.Enemies.Death.EveryTypeHasItsComposition", ShootingTest::Flags)
bool FEnemiesDeathCompositionTest::RunTest(const FString& Parameters)
{
	using namespace EnemyTypesTestContent;
	const TMap<FString, EEnemyComposition> Types = {
		{Enforcer, EEnemyComposition::Robot}, {Scavenger, EEnemyComposition::Robot}, {ImpDrone, EEnemyComposition::Robot},
		{TEXT("Leech"), EEnemyComposition::Robot}, {TEXT("TieParasite"), EEnemyComposition::Robot}, {Buffer, EEnemyComposition::Demon}, {Summoner, EEnemyComposition::Demon},
		{Caster, EEnemyComposition::Demon}};
	for (const TPair<FString, EEnemyComposition>& Type : Types)
	{
		const UClass* Class = LoadTypeClass(*Type.Key);
		if (TestNotNull(Type.Key, Class))
		{
			const UEnemyDeathComponent& Death = *Class->GetDefaultObject<AEnemyCharacter>()->GetDeath();
			TestEqual(FString::Printf(TEXT("What %s is made of"), *Type.Key), Death.Composition, Type.Value);
			TestEqual(FString::Printf(TEXT("%s leaves scrap"), *Type.Key), Death.Scrap > 0.f, Type.Value == EEnemyComposition::Robot);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathFallsTest, "TypicalShooter.Enemies.Death.FallsToTheFloor", ShootingTest::Flags)
bool FEnemiesDeathFallsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathRemainsTest;
	const ScrapTest::FSettingsScope Scope;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = Spawn(F, EEnemyComposition::Robot, FVector(0.0, 0.0, 300.0));
	UTestBodyDownListener* Heard = NewObject<UTestBodyDownListener>(Enemy);
	Enemy->GetDeath()->OnFall.AddUniqueDynamic(Heard, &UTestBodyDownListener::HandleFall);
	TestFalse(TEXT("Alive it does not fall"), Enemy->GetDeath()->IsFalling());
	KillInTheAir(F, *Enemy);
	TestFalse(TEXT("Dead in the air it is not down yet"), Enemy->GetDeath()->IsDown());
	TestTrue(TEXT("... it falls"), Enemy->GetDeath()->IsFalling());
	TestEqual(TEXT("... and that is told once"), Heard->Falls, 1);
	TestEqual(TEXT("Nobody runs into it"), Enemy->GetCapsuleComponent()->GetCollisionResponseToChannel(ECC_Pawn), ECR_Ignore);
	const TWeakObjectPtr<AEnemyCharacter> Body = Enemy;
	for (int32 Step = 0; Step < 120 && Body.IsValid() && !Body->GetDeath()->IsDown(); ++Step)
	{
		F.Tick(0.01f);
	}
	if (!TestTrue(TEXT("It came down"), Body.IsValid() && Body->GetDeath()->IsDown()))
	{
		return false;
	}
	TestTrue(TEXT("... on the floor"), FMath::Abs(FeetOf(*Enemy)) < 5.0);
	TestFalse(TEXT("... and falls no more"), Enemy->GetDeath()->IsFalling());
	TestEqual(TEXT("No collision any more"), Enemy->GetCapsuleComponent()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	F.Tick(0.4f);
	TestTrue(TEXT("Its time on the floor counts from the landing"), Body.IsValid());
	F.Tick(0.3f);
	TestFalse(TEXT("Then it is gone"), Body.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathStandsTest, "TypicalShooter.Enemies.Death.DownAtOnceOnTheFloor", ShootingTest::Flags)
bool FEnemiesDeathStandsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathRemainsTest;
	const ScrapTest::FSettingsScope Scope;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = Spawn(F, EEnemyComposition::Demon);
	F.Tick(0.5f);
	TestFalse(TEXT("Alive it is not down"), Enemy->GetDeath()->IsDown());
	EnemiesTest::Hit(Enemy, 1000.f);
	TestTrue(TEXT("Killed on the floor it is down at once"), Enemy->GetDeath()->IsDown());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathNoFloorTest, "TypicalShooter.Enemies.Death.NoFloorNoPile", ShootingTest::Flags)
bool FEnemiesDeathNoFloorTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathRemainsTest;
	const ScrapTest::FSettingsScope Scope;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCharacter* Enemy = Spawn(F, EEnemyComposition::Robot);
	KillInTheAir(F, *Enemy);
	const TWeakObjectPtr<AEnemyCharacter> Body = Enemy;
	F.Tick(FMath::Sqrt(2.f * GetDefault<UScrapSettings>()->FloorReach / 980.f) + Body->DeathLifeSpan + 0.2f); // as long as a fall that ends on a floor
	TestFalse(TEXT("It fell out of the level"), Body.IsValid());
	TestEqual(TEXT("No pile hangs in the air"), Piles(F).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathRobotPileTest, "TypicalShooter.Enemies.Death.RobotLeavesAPile", ShootingTest::Flags)
bool FEnemiesDeathRobotPileTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathRemainsTest;
	const ScrapTest::FSettingsScope Scope;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = Spawn(F, EEnemyComposition::Robot, FVector(400.0, 0.0, 0.0));
	F.Tick(0.5f);
	const FVector Stood = Enemy->GetActorLocation();
	EnemiesTest::Hit(Enemy, 1000.f);
	TestEqual(TEXT("No pile while it falls apart"), Piles(F).Num(), 0);
	F.Tick(0.7f);
	const TArray<AScrapPile*> Left = Piles(F);
	if (TestEqual(TEXT("One pile in place of the body"), Left.Num(), 1))
	{
		TestEqual(TEXT("... with its scrap"), Left[0]->GetAmount(), 0.5f);
		TestTrue(TEXT("... on the floor where it stood"), Left[0]->GetActorLocation().Equals(FVector(Stood.X, Stood.Y, 0.0), 2.0));
	}
	F.Tick(3.f);
	TestEqual(TEXT("It stays"), Piles(F).Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathDemonTest, "TypicalShooter.Enemies.Death.DemonLeavesNothing", ShootingTest::Flags)
bool FEnemiesDeathDemonTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathRemainsTest;
	const ScrapTest::FSettingsScope Scope;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = Spawn(F, EEnemyComposition::Demon);
	F.Tick(0.5f);
	const TWeakObjectPtr<AEnemyCharacter> Body = Enemy;
	EnemiesTest::Hit(Enemy, 1000.f);
	F.Tick(0.7f);
	TestFalse(TEXT("The body is gone"), Body.IsValid());
	TestEqual(TEXT("Nothing is left"), Piles(F).Num(), 0);
	return true;
}

#endif
