// Tests that the enemy behaviour asset ST_Enemy (edited by hand) is ready to run and keeps the states the controller and
// the other tests rely on: Combat with the role states (enemy coordination R15), each with the cover states (enemy tactics R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "StateTree.h"
#include "Tests/EnemiesTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorTreeCompilesTest, "TypicalShooter.Enemies.Behavior.TreeCompiles", ShootingTest::Flags)
bool FEnemiesBehaviorTreeCompilesTest::RunTest(const FString& Parameters)
{
	const UStateTree* Tree = EnemiesTest::LoadBehavior();
	if (!TestTrue(TEXT("ST_Enemy is ready to run"), Tree && Tree->IsReadyToRun()))
	{
		return false;
	}
	TMap<FName, int32> Counts;
	for (const FCompactStateTreeState& State : Tree->GetStates())
	{
		++Counts.FindOrAdd(State.Name);
	}
	TestEqual(TEXT("One Combat state"), Counts.FindRef(TEXT("Combat")), 1);
	for (const TCHAR* Role : {TEXT("Pressure"), TEXT("Flank"), TEXT("Cover"), TEXT("Free")})
	{
		TestEqual(FString::Printf(TEXT("One %s role state"), Role), Counts.FindRef(Role), 1);
	}
	for (const TCHAR* Pose : {TEXT("Open"), TEXT("InCover"), TEXT("Hidden"), TEXT("Peeking")})
	{
		TestEqual(FString::Printf(TEXT("%s under each of the four role states"), Pose), Counts.FindRef(Pose), 4);
	}
	return true;
}

#endif
