// Runs the caster's own tree ST_Enemy_Caster (enemy behaviour trees R3, R8, R9): it takes its position, attacks in a state of its own
// once it may, goes back to its position after it, and a stagger is a state that breaks the attack.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/EnemyTypeTreeFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorCasterStatesTest, "TypicalShooter.Enemies.Behavior.CasterStates", ShootingTest::Flags)
bool FEnemiesBehaviorCasterStatesTest::RunTest(const FString& Parameters)
{
	EnemyTypeTree::FRunning R(EnemyTypesTestContent::Caster);
	return R.TestAttackState(*this, TEXT("Mark"), EnemyTags::Ability_Mark, 900.f);
}

#endif
