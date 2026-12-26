// Runs the cyber dog's own tree ST_Enemy_CyberDog (enemy behaviour trees R3, R8, R9): it takes its position, lunges in a state of
// its own once it may, goes back to its position after it, and a stagger is a state that breaks the lunge.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/EnemyTypeTreeFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorCyberDogStatesTest, "TypicalShooter.Enemies.Behavior.CyberDogStates", ShootingTest::Flags)
bool FEnemiesBehaviorCyberDogStatesTest::RunTest(const FString& Parameters)
{
	EnemyTypeTree::FRunning R(EnemyTypesTestContent::CyberDog);
	return R.TestAttackState(*this, TEXT("Lunge"), EnemyTags::Ability_Lunge, 350.f);
}

#endif
