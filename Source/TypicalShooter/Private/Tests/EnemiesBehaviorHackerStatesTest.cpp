// Runs the hacker's own tree ST_Enemy_Hacker (enemy behaviour trees R3, R8, R9): it takes its position, attacks in a state of its own
// once it may, goes back to its position after it, and a stagger is a state that breaks the attack.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/EnemyTypeTreeFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorHackerStatesTest, "TypicalShooter.Enemies.Behavior.HackerStates", ShootingTest::Flags)
bool FEnemiesBehaviorHackerStatesTest::RunTest(const FString& Parameters)
{
	EnemyTypeTree::FRunning R(EnemyTypesTestContent::Hacker);
	return R.TestAttackState(*this, TEXT("Channel"), EnemyTags::Ability_Channel, 900.f);
}

#endif
