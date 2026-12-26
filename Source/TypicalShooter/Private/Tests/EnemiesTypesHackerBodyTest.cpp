// Tests for what the hacker's body tells its animation (hacker body R7, R11, R17): its state follows the channel, the
// stagger and the death, a hit tells where the shot flew, and a client's copy is told the same (EnemyBodyStateScenarios); after
// the channel, done or broken, it does not walk until it is up.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyChannelAbility.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesHackerBodyTest
{
	EnemyBodyStateScenarios::FType Type()
	{
		return {ATestEnemyHacker::StaticClass(), EnemyTags::Ability_Channel, [](const AEnemyCharacter& Enemy)
		{
			return TestEnemies::Ability<UEnemyChannelAbility>(Enemy, EnemyTags::Ability_Channel)->ChannelTime;
		}};
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerBodyStatesTest, "TypicalShooter.Enemies.Types.HackerBody.States", ShootingTest::Flags)
bool FEnemiesTypesHackerBodyStatesTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestStates(*this, EnemiesTypesHackerBodyTest::Type());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerBodyHitTest, "TypicalShooter.Enemies.Types.HackerBody.HitsAreTold", ShootingTest::Flags)
bool FEnemiesTypesHackerBodyHitTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestHits(*this, EnemiesTypesHackerBodyTest::Type());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerBodyReplicatesTest, "TypicalShooter.Enemies.Types.HackerBody.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesTypesHackerBodyReplicatesTest::RunTest(const FString& Parameters)
{
	return EnemyBodyStateScenarios::TestReplicates(*this, EnemiesTypesHackerBodyTest::Type());
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerBodyStandsUpTest, "TypicalShooter.Enemies.Types.HackerBody.StandsUpBeforeMoving", ShootingTest::Flags)
bool FEnemiesTypesHackerBodyStandsUpTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Hacker = F.World->SpawnActor<ATestEnemyHacker>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
	AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 0.f));
	F.Tick(0.1f);
	const UEnemyChannelAbility& Channel = *TestEnemies::Ability<UEnemyChannelAbility>(*Hacker, EnemyTags::Ability_Channel);
	if (!TestTrue(TEXT("Getting up takes time"), Channel.GetUpTime > 0.2f && Channel.BrokenGetUpTime > 0.2f))
	{
		return false;
	}
	TestFalse(TEXT("Free before the channel"), Hacker->IsAttackLocked());

	Hacker->GetAbilities()->Use(EnemyTags::Ability_Channel, Target);
	F.Tick(Channel.ChannelTime + 0.1f);
	TestFalse(TEXT("Done"), Channel.IsActive());
	TestTrue(TEXT("Done: gets up first"), Hacker->IsAttackLocked());
	F.Tick(Channel.GetUpTime);
	TestFalse(TEXT("Up: may walk"), Hacker->IsAttackLocked());

	F.Tick(Channel.Cooldown);
	Hacker->GetAbilities()->Use(EnemyTags::Ability_Channel, Target);
	F.Tick(0.1f);
	Hacker->StopAttack();
	TestTrue(TEXT("Broken: gets up first"), !Channel.IsActive() && Hacker->IsAttackLocked());
	F.Tick(Channel.BrokenGetUpTime + 0.1f);
	TestFalse(TEXT("Up again: may walk"), Hacker->IsAttackLocked());
	return true;
}

#endif
