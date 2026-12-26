// Runs the buffer's own tree ST_Enemy_Buffer (enemy behaviour trees R3, R8, R13): it holds the link while it positions itself,
// without the attack token, and a stagger is a state that breaks the link.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyBuffer.h"
#include "Tests/EnemyTypeTreeFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorBufferStatesTest, "TypicalShooter.Enemies.Behavior.BufferStates", ShootingTest::Flags)
bool FEnemiesBehaviorBufferStatesTest::RunTest(const FString& Parameters)
{
	EnemyTypeTree::FRunning R(EnemyTypesTestContent::Buffer);
	const AEnemyBuffer* Buffer = Cast<AEnemyBuffer>(R.Enemy);
	if (!TestNotNull(TEXT("A buffer"), Buffer) || !TestNotNull(TEXT("An AI controller"), R.Controller))
	{
		return false;
	}
	const AEnemyCharacter* Ally = EnemiesTest::SpawnEnemy(R.F, FVector(300.f, 300.f, 0.f));
	R.SpawnPlayer(900.f);
	TestTrue(FString::Printf(TEXT("Takes its position (%s)"), *R.States()), R.Reaches(TEXT("Position"), 1.f));
	R.F.Tick(0.3f);
	TestTrue(TEXT("Holds the link meanwhile"), Buffer->GetLinkedAlly() == Ally && R.InState(TEXT("Position")));
	TestFalse(TEXT("Without the attack token"), R.Controller->HasAttackToken());
	R.Stagger();
	TestTrue(FString::Printf(TEXT("Staggered (%s)"), *R.States()), R.Reaches(TEXT("Staggered"), 0.2f));
	TestNull(TEXT("The link is broken"), Buffer->GetLinkedAlly());
	TestTrue(TEXT("Then its position again"), R.Reaches(TEXT("Position"), 3.f));
	TestNull(TEXT("The next link has to wait"), Buffer->GetLinkedAlly());
	R.F.Tick(Buffer->GetAbilities()->Find(EnemyTags::Ability_Link)->Cooldown);
	TestTrue(TEXT("Linked again"), Buffer->GetLinkedAlly() == Ally);
	return true;
}

#endif
