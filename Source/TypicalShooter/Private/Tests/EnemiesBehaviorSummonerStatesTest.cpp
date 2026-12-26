// Runs the summoner's own tree ST_Enemy_Summoner (enemy behaviour trees R3, R8, R9): it takes its position, holds the ritual as a
// state of its own once it may attack, goes back to its position after it, and a stagger is a state that breaks the ritual.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Tests/EnemyTypeTreeFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorSummonerStatesTest, "TypicalShooter.Enemies.Behavior.SummonerStates", ShootingTest::Flags)
bool FEnemiesBehaviorSummonerStatesTest::RunTest(const FString& Parameters)
{
	EnemyTypeTree::FRunning R(EnemyTypesTestContent::Summoner);
	const UEnemyRitualAbility* Ritual = TestEnemies::Ability<UEnemyRitualAbility>(*R.Enemy, EnemyTags::Ability_Ritual);
	if (!TestNotNull(TEXT("It has the ritual"), Ritual) || !TestNotNull(TEXT("An AI controller"), R.Controller))
	{
		return false;
	}
	TestTrue(FString::Printf(TEXT("Nobody to fight: its position (%s)"), *R.States()), R.Reaches(TEXT("Position"), 0.5f));
	R.SpawnPlayer(1200.f);
	TestTrue(FString::Printf(TEXT("The ritual (%s)"), *R.States()), R.Reaches(TEXT("Ritual"), 2.f) && Ritual->IsActive());
	R.Controller->ReleaseAttackToken();
	R.F.Tick(Ritual->RitualTime * 0.5f);
	TestTrue(TEXT("Goes on whatever the token"), R.InState(TEXT("Ritual")));
	TestTrue(FString::Printf(TEXT("Back to its position (%s)"), *R.States()), R.Reaches(TEXT("Position"), Ritual->RitualTime));
	TestTrue(TEXT("... with minions"), Ritual->GetAliveMinions() > 0);
	TestTrue(TEXT("The next one after the pause"), R.Reaches(TEXT("Ritual"), Ritual->Cooldown + 3.f));
	R.Stagger();
	TestTrue(FString::Printf(TEXT("Staggered (%s)"), *R.States()), R.Reaches(TEXT("Staggered"), 0.2f) && !Ritual->IsActive());
	TestTrue(TEXT("Then its position again"), R.Reaches(TEXT("Position"), 3.f));
	return true;
}

#endif
