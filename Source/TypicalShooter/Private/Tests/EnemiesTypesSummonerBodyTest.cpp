// Tests for what the summoner's body tells its animation (summoner body R8, R10, R11): its state follows the ritual, the stagger and
// the death, a hit tells where the shot flew, and a client's copy is told the same (EnemyBodyStateScenarios).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesSummonerBodyTest
{
	EnemyBodyStateScenarios::FType Type()
	{
		return {ATestEnemySummoner::StaticClass(), EnemyTags::Ability_Ritual, [](const AEnemyCharacter& Enemy)
		{
			return TestEnemies::Ability<UEnemyRitualAbility>(Enemy, EnemyTags::Ability_Ritual)->RitualTime;
		}};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBodyStatesTest, "TypicalShooter.Enemies.Types.SummonerBody.States", ShootingTest::Flags)
bool FEnemiesTypesSummonerBodyStatesTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestStates(*this, EnemiesTypesSummonerBodyTest::Type());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBodyHitTest, "TypicalShooter.Enemies.Types.SummonerBody.HitsAreTold", ShootingTest::Flags)
bool FEnemiesTypesSummonerBodyHitTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestHits(*this, EnemiesTypesSummonerBodyTest::Type());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBodyReplicatesTest, "TypicalShooter.Enemies.Types.SummonerBody.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesTypesSummonerBodyReplicatesTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestReplicates(*this, EnemiesTypesSummonerBodyTest::Type());
}

#endif
