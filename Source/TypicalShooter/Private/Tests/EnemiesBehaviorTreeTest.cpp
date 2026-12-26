// Tests that every enemy blueprint has a behaviour tree ready to run and exactly the abilities it uses (enemy behaviour trees R1), and that the common part
// ST_Enemy_Positioning (R2, edited by hand) keeps the states the controller and the other tests rely on: Combat with the role states (enemy coordination R15), each with the cover states (enemy tactics R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/IAssetRegistry.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/EnemyAbilityTreeNodes.h"
#include "Engine/Blueprint.h"
#include "StateTree.h"
#include "Tests/EnemiesTestFixture.h"

namespace EnemiesBehaviorTreeTest
{
	/** Asset tags of the abilities the tree's own tasks use. */
	TSet<FGameplayTag> UsedAbilities(const UStateTree& Tree)
	{
		TSet<FGameplayTag> Used;
		const FStateTreeInstanceData& Data = Tree.GetDefaultInstanceData();
		for (int32 Index = 0; Index < Data.Num(); ++Index)
		{
			const FConstStructView View = Data.IsObject(Index) ? FConstStructView() : FConstStructView(Data.GetStruct(Index));
			if (const FEnemyAbilityTaskInstanceData* Task = View.GetPtr<const FEnemyAbilityTaskInstanceData>())
			{
				Used.Add(Task->Ability);
			}
		}
		return Used;
	}
}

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
			const AEnemyCharacter* Enemy = Blueprint->GeneratedClass->GetDefaultObject<AEnemyCharacter>();
			const UStateTree* Tree = Enemy->Behavior;
			if (!TestTrue(FString::Printf(TEXT("%s has a tree ready to run"), *Blueprint->GetName()), Tree && Tree->IsReadyToRun()))
			{
				continue;
			}
			TSet<FGameplayTag> Used = EnemiesBehaviorTreeTest::UsedAbilities(*Tree);
			for (const TSubclassOf<UEnemyAbility>& Ability : Enemy->GetAbilities()->Abilities)
			{
				const FGameplayTag Tag = Ability ? Ability.GetDefaultObject()->GetAssetTags().First() : FGameplayTag();
				TestTrue(FString::Printf(TEXT("%s: its tree uses the ability %s"), *Blueprint->GetName(), *Tag.ToString()), Used.Remove(Tag) > 0);
			}
			for (const FGameplayTag& Missing : Used)
			{
				AddError(FString::Printf(TEXT("%s: its tree uses the ability %s it does not have"), *Blueprint->GetName(), *Missing.ToString()));
			}
		}
	}
	TestTrue(TEXT("There are enemies"), Enemies > 0);
	return true;
}

#endif
