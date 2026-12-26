// Tests that every enemy blueprint has a behaviour tree ready to run (enemy behaviour trees R1), and that the common part
// ST_Enemy_Positioning (R2, edited by hand) keeps the states the controller and the other tests rely on: Combat with the role states (enemy coordination R15), each with the cover states (enemy tactics R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/Blueprint.h"
#include "StateTree.h"
#include "Tests/EnemiesTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorTreeCompilesTest, "TypicalShooter.Enemies.Behavior.TreeCompiles", ShootingTest::Flags)
bool FEnemiesBehaviorTreeCompilesTest::RunTest(const FString& Parameters)
{
	const UStateTree* Tree = EnemiesTest::LoadBehavior(TEXT("ST_Enemy_Positioning"));
	if (!TestTrue(TEXT("ST_Enemy_Positioning is ready to run"), Tree && Tree->IsReadyToRun()))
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorEveryEnemyTest, "TypicalShooter.Enemies.Behavior.EveryEnemyHasTree", ShootingTest::Flags)
bool FEnemiesBehaviorEveryEnemyTest::RunTest(const FString& Parameters)
{
	FARFilter Filter;
	Filter.ClassPaths = {UBlueprint::StaticClass()->GetClassPathName()};
	Filter.PackagePaths = {TEXT("/Game/Enemies/Blueprints")};
	Filter.bRecursivePaths = true;
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssets(Filter, Assets);
	int32 Enemies = 0;
	for (const FAssetData& Asset : Assets)
	{
		const UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset());
		if (Blueprint && Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf<AEnemyCharacter>())
		{
			++Enemies;
			const UStateTree* Tree = Blueprint->GeneratedClass->GetDefaultObject<AEnemyCharacter>()->Behavior;
			TestTrue(FString::Printf(TEXT("%s has a tree ready to run"), *Blueprint->GetName()), Tree && Tree->IsReadyToRun());
		}
	}
	TestTrue(TEXT("There are enemies"), Enemies > 0);
	return true;
}

#endif
