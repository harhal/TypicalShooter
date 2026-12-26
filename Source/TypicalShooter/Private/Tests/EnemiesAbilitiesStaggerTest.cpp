// Tests that a stagger is a gameplay effect (enemy behaviour trees R6): it grants Enemy.State.Staggered for its duration,
// and the enemy is staggered exactly while it has the tag.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesAbilitiesStaggerTagTest, "TypicalShooter.Enemies.Abilities.StaggerTag", ShootingTest::Flags)
bool FEnemiesAbilitiesStaggerTagTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	const UAbilitySystemComponent* Asc = Enemy->GetAbilitySystemComponent();
	const float Duration = Enemy->FindComponentByClass<UEnemyStaggerComponent>()->Settings.Duration;
	TestFalse(TEXT("No tag before"), Asc->HasMatchingGameplayTag(EnemyTags::State_Staggered));

	EnemiesTest::Hit(Enemy, Enemy->GetHealth()->GetMaxHealth() / 3.f);
	TestTrue(TEXT("Staggered: the tag"), Asc->HasMatchingGameplayTag(EnemyTags::State_Staggered));
	TestTrue(TEXT("The enemy says so"), Enemy->IsStaggered());
	F.Tick(Duration * 0.5f);
	TestTrue(TEXT("Still, half way"), Enemy->IsStaggered());
	F.Tick(Duration * 0.5f + 0.1f);
	TestFalse(TEXT("The tag is gone after the duration"), Asc->HasMatchingGameplayTag(EnemyTags::State_Staggered));
	TestFalse(TEXT("No longer staggered"), Enemy->IsStaggered());

	// Whatever puts the tag on it staggers it: the state is the tag.
	Enemy->GetAbilitySystemComponent()->AddLooseGameplayTag(EnemyTags::State_Staggered);
	TestTrue(TEXT("The tag alone is a stagger"), Enemy->IsStaggered());
	return true;
}

#endif
