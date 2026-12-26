// Tests for what the caster's body tells its animation (caster body R10-R12): its state follows the mark, the stagger and
// the death, a hit tells where the shot flew, and a client's copy is told the same (EnemyBodyStateScenarios).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyMarkAbility.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesCasterBodyTest
{
	EnemyBodyStateScenarios::FType Type()
	{
		return {ATestEnemyCaster::StaticClass(), EnemyTags::Ability_Mark, [](const AEnemyCharacter& Enemy)
		{
			return TestEnemies::Ability<UEnemyMarkAbility>(Enemy, EnemyTags::Ability_Mark)->MarkDelay;
		}};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterBodyStatesTest, "TypicalShooter.Enemies.Types.CasterBody.States", ShootingTest::Flags)
bool FEnemiesTypesCasterBodyStatesTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestStates(*this, EnemiesTypesCasterBodyTest::Type());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterBodyHitTest, "TypicalShooter.Enemies.Types.CasterBody.HitsAreTold", ShootingTest::Flags)
bool FEnemiesTypesCasterBodyHitTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestHits(*this, EnemiesTypesCasterBodyTest::Type());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterBodyReplicatesTest, "TypicalShooter.Enemies.Types.CasterBody.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesTypesCasterBodyReplicatesTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestReplicates(*this, EnemiesTypesCasterBodyTest::Type());
}

#endif
