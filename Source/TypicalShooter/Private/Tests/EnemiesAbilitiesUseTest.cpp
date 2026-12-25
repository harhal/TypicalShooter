// Tests for the base of the enemy abilities (enemy behaviour trees R4-R6, R8) in a bare world: used by tag against a target
// it reaches; the pause counts from the end of a use, done or broken; a stagger breaks it and lets none start; the attack
// token goes to an enemy whose attack reaches the target.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/Character.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemyAbility.h"

namespace EnemiesAbilitiesUseTest
{
	FGameplayTag Tag() { return TestEnemyTags::Ability.GetTag(); }

	struct FAbilityScene
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCharacter* Enemy = nullptr;
		ACharacter* Target = nullptr;
		UEnemyAbilitiesComponent* Abilities = nullptr;
		UTestEnemyAbility* Ability = nullptr;

		FAbilityScene()
		{
			EnemiesTest::SpawnFloor(F);
			const FTransform Transform(FVector(0.f, 0.f, 100.f));
			Enemy = F.World->SpawnActorDeferred<ATestEnemy>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->AttackAbility = nullptr;
			Abilities = Enemy->GetAbilities();
			Abilities->Abilities = {UTestEnemyAbility::StaticClass()};
			Enemy->FinishSpawning(Transform);
			Target = F.World->SpawnActor<ACharacter>(FVector(800.f, 0.f, 100.f), FRotator::ZeroRotator);
			Ability = Cast<UTestEnemyAbility>(Abilities->Find(Tag()));
			F.Tick(0.1f);
		}

		bool Use() const { return Abilities->Use(Tag(), Target); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAbilitiesUseTest, "TypicalShooter.Enemies.Abilities.UsedByTag", ShootingTest::Flags)
bool FEnemiesAbilitiesUseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAbilitiesUseTest;
	const FAbilityScene S;
	if (!TestNotNull(TEXT("Granted, found by its tag"), S.Ability))
	{
		return false;
	}
	TestNull(TEXT("Nothing by a tag it has not"), S.Abilities->Find(TestEnemyTags::Cooldown));
	TestTrue(TEXT("Used"), S.Use());
	TestTrue(TEXT("In use, against the target"), S.Abilities->IsUsing(Tag()) && S.Ability->GetTarget() == S.Target);
	TestTrue(TEXT("The enemy stands still for it"), S.Enemy->IsAttackLocked());
	TestFalse(TEXT("Not twice at once"), S.Use());
	S.Ability->Complete();
	TestTrue(TEXT("Over: done, not broken"), !S.Abilities->IsUsing(Tag()) && S.Ability->WasCompleted() && S.Ability->Broken == 0);
	TestFalse(TEXT("The enemy may walk"), S.Enemy->IsAttackLocked());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAbilitiesCooldownTest, "TypicalShooter.Enemies.Abilities.Cooldown", ShootingTest::Flags)
bool FEnemiesAbilitiesCooldownTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAbilitiesUseTest;
	for (const bool bBreak : {false, true})
	{
		const TCHAR* How = bBreak ? TEXT("broken") : TEXT("done");
		const FAbilityScene S;
		S.Use();
		S.F.Tick(S.Ability->Cooldown + 0.5f); // a long use: the pause has not begun yet
		if (bBreak)
		{
			S.Abilities->Cancel(Tag());
		}
		else
		{
			S.Ability->Complete();
		}
		TestEqual(FString::Printf(TEXT("Knows it was %s"), How), S.Ability->WasCompleted(), !bBreak);
		S.F.Tick(S.Ability->Cooldown * 0.7f);
		TestFalse(FString::Printf(TEXT("A pause after a use %s"), How), S.Use());
		S.F.Tick(S.Ability->Cooldown * 0.3f + 0.1f);
		TestTrue(FString::Printf(TEXT("Then again, after a use %s"), How), S.Use());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAbilitiesInterruptTest, "TypicalShooter.Enemies.Abilities.Interrupted", ShootingTest::Flags)
bool FEnemiesAbilitiesInterruptTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAbilitiesUseTest;
	{
		const FAbilityScene S;
		S.Use();
		EnemiesTest::Hit(S.Enemy, S.Enemy->GetHealth()->GetMaxHealth() / 3.f);
		TestTrue(TEXT("A stagger breaks it"), S.Enemy->IsStaggered() && !S.Abilities->IsUsing(Tag()) && S.Ability->Broken == 1);
	}
	{
		const FAbilityScene S;
		EnemiesTest::Hit(S.Enemy, S.Enemy->GetHealth()->GetMaxHealth() / 3.f);
		TestFalse(TEXT("Staggered: none starts"), S.Use());
		S.F.Tick(S.Enemy->GetStagger()->Settings.Duration + 0.1f);
		TestTrue(TEXT("Recovered: it does"), S.Use());
		S.Enemy->StopAttack();
		TestFalse(TEXT("Told to stop the attack: broken"), S.Abilities->IsUsing(Tag()));
	}
	const FAbilityScene S;
	S.Use();
	EnemiesTest::Hit(S.Enemy, 10000.f);
	TestTrue(TEXT("Death breaks it"), S.Enemy->IsDead() && !S.Abilities->IsUsing(Tag()));
	TestFalse(TEXT("The dead do nothing"), S.Use());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAbilitiesTargetTest, "TypicalShooter.Enemies.Abilities.TargetCheck", ShootingTest::Flags)
bool FEnemiesAbilitiesTargetTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesAbilitiesUseTest;
	const FAbilityScene S;
	TestTrue(TEXT("In range, in sight: worth a token"), S.Enemy->CanAttack(S.Target));
	TestFalse(TEXT("Nobody: no attack"), S.Enemy->CanAttack(nullptr) || S.Abilities->CanUse(Tag(), nullptr));
	S.Target->SetActorLocation(FVector(S.Ability->Range + 200.f, 0.f, 100.f));
	TestFalse(TEXT("Too far"), S.Enemy->CanAttack(S.Target) || S.Use());
	S.Target->SetActorLocation(FVector(800.f, 0.f, 100.f));
	AActor* Wall = EnemiesTest::SpawnFloor(S.F, FVector(20.f, 300.f, 300.f));
	Wall->SetActorLocation(FVector(400.f, 0.f, 100.f));
	TestFalse(TEXT("Behind a wall"), S.Enemy->CanAttack(S.Target) || S.Use());
	Wall->Destroy();
	S.Use();
	S.Ability->Complete();
	TestTrue(TEXT("Cooling down it still waits for its token"), S.Enemy->CanAttack(S.Target));
	return true;
}

#endif
