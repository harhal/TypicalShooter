// Tests for the StateTree nodes that use the enemies' abilities (enemy behaviour trees R3, R4, R6, R8), in trees built in
// memory: an attack is used with the token and waited for, done and broken lead to different states, leaving the tree breaks
// it; a stagger is a state of its own; an ability may also be kept in use next to other tasks.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyAbilityTreeNodes.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyStateTreeTasks.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTreeTestBuilder.h"
#include "Tests/TestEnemyAbility.h"

namespace EnemiesBehaviorAbilityNodesTest
{
	/** Root { Staggered, Attack, Done, Broken, Stand }: stands until it may attack, then stays where the attack led. */
	UStateTree* MakeAttackTree()
	{
		UStateTree* Tree = EnemyTreeTest::NewTree();
		UStateTreeState& Root = EnemyTreeTest::RootOf(*Tree);
		Root.AddTask<FEnemyTrackTargetTask>();
		UStateTreeState& Stand = Root.AddChildState(TEXT("Stand"));
		UStateTreeState& Staggered = Root.AddChildState(TEXT("Staggered"));
		UStateTreeState& Attack = Root.AddChildState(TEXT("Attack"));
		UStateTreeState& Done = Root.AddChildState(TEXT("Done"));
		UStateTreeState& Broken = Root.AddChildState(TEXT("Broken"));
		for (UStateTreeState* State : {&Stand, &Done, &Broken})
		{
			State->AddTask<FEnemyStayTask>();
			EnemyTreeTest::AddTickTransition<FEnemyHasTagCondition>(*State, Staggered).Tag = EnemyTags::State_Staggered;
		}
		EnemyTreeTest::AddTickTransition<FEnemyCanUseAbilityCondition>(Stand, Attack).Ability = TestEnemyTags::Ability;
		Attack.AddTask<FEnemyUseAbilityTask>().GetInstanceData().Ability = TestEnemyTags::Ability;
		Attack.AddTransition(EStateTreeTransitionTrigger::OnStateSucceeded, EStateTreeTransitionType::GotoState, &Done);
		Attack.AddTransition(EStateTreeTransitionTrigger::OnStateFailed, EStateTreeTransitionType::GotoState, &Broken);
		Staggered.AddTask<FEnemyStandStaggeredTask>();
		Staggered.AddTransition(EStateTreeTransitionTrigger::OnStateCompleted, EStateTreeTransitionType::GotoState, &Stand);
		return EnemyTreeTest::Compile(*Tree) ? Tree : nullptr;
	}

	/** An enemy with the test ability running Tree, and a player it can reach. */
	struct FRunningTree
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCharacter* Enemy = nullptr;
		AEnemyAIController* Controller = nullptr;
		UEnemyAbilitiesComponent* Abilities = nullptr;
		UTestEnemyAbility* Ability = nullptr;

		explicit FRunningTree(UStateTree* Tree)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			const FTransform Transform(FVector(0.f, 0.f, 100.f));
			Enemy = F.World->SpawnActorDeferred<ATestEnemy>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->AttackAbility = nullptr;
			Abilities = Enemy->GetAbilities();
			Abilities->Abilities = {UTestEnemyAbility::StaticClass()};
			Enemy->FinishSpawning(Transform);
			Ability = Cast<UTestEnemyAbility>(Abilities->Find(TestEnemyTags::Ability));
			Controller = Cast<AEnemyAIController>(Enemy->GetController());
			Controller->Behavior = Tree;
			Controller->UnPossess();
			Controller->Possess(Enemy);
		}

		void SpawnPlayer() const
		{
			APlayerController* Player = F.World->SpawnActor<APlayerController>();
			Player->Possess(F.World->SpawnActor<ACharacter>(FVector(800.f, 0.f, 100.f), FRotator::ZeroRotator));
		}

		bool Reaches(const TCHAR* State, const float Seconds = 1.f) const
		{
			for (float Time = 0.f; Time < Seconds && !Controller->GetActiveStateNames().Contains(FName(State)); Time += 1.f / 60.f)
			{
				F.Tick(1.f / 60.f);
			}
			return Controller->GetActiveStateNames().Contains(FName(State));
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorUseAbilityTest, "TypicalShooter.Enemies.Behavior.UseAbility", ShootingTest::Flags)
bool FEnemiesBehaviorUseAbilityTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesBehaviorAbilityNodesTest;
	UStateTree* Tree = MakeAttackTree();
	if (!TestNotNull(TEXT("The tree compiles"), Tree))
	{
		return false;
	}
	{
		const FRunningTree R(Tree);
		R.F.Tick(0.5f);
		TestTrue(TEXT("Nobody to attack: stands"), R.Reaches(TEXT("Stand")) && R.Ability->Started == 0);
		R.SpawnPlayer();
		TestTrue(TEXT("Attacks"), R.Reaches(TEXT("Attack")));
		TestTrue(TEXT("... with the token, by the ability, the player"), R.Controller->HasAttackToken()
			&& R.Abilities->IsUsing(TestEnemyTags::Ability) && R.Ability->GetTarget() == R.Controller->GetTarget());
		R.F.Tick(1.f);
		TestTrue(TEXT("Waits for its end"), R.Reaches(TEXT("Attack"), 0.f));
		R.Controller->ReleaseAttackToken();
		R.F.Tick(1.f / 60.f);
		TestTrue(TEXT("Losing the token does not break it"), R.Reaches(TEXT("Attack"), 0.f));
		R.Ability->Complete();
		TestTrue(TEXT("Done leads its own way"), R.Reaches(TEXT("Done")));
	}
	{
		const FRunningTree R(Tree);
		R.SpawnPlayer();
		R.Reaches(TEXT("Attack"));
		R.Abilities->Cancel(TestEnemyTags::Ability);
		TestTrue(TEXT("Broken leads its own way"), R.Reaches(TEXT("Broken")));
	}
	const FRunningTree R(Tree);
	R.SpawnPlayer();
	R.Reaches(TEXT("Attack"));
	R.Controller->UnPossess();
	TestTrue(TEXT("Leaving the state breaks the attack"), !R.Abilities->IsUsing(TestEnemyTags::Ability) && R.Ability->Broken == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorStaggeredStateTest, "TypicalShooter.Enemies.Behavior.StaggeredState", ShootingTest::Flags)
bool FEnemiesBehaviorStaggeredStateTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesBehaviorAbilityNodesTest;
	const FRunningTree R(MakeAttackTree());
	R.SpawnPlayer();
	R.Reaches(TEXT("Attack"));
	EnemiesTest::Hit(R.Enemy, R.Enemy->GetHealth()->GetMaxHealth() / 3.f);
	TestTrue(TEXT("A state of its own"), R.Reaches(TEXT("Staggered"), 0.2f));
	TestTrue(TEXT("The attack is broken"), R.Ability->Broken == 1 && !R.Abilities->IsUsing(TestEnemyTags::Ability));
	TestTrue(TEXT("It stands staggered, without the token"), R.Controller->GetTacticalState() == EEnemyTacticalState::Staggered
		&& !R.Controller->HasAttackToken());
	R.F.Tick(R.Enemy->GetStagger()->Settings.Duration * 0.5f);
	TestTrue(TEXT("Until it is over"), R.Reaches(TEXT("Staggered"), 0.f));
	TestTrue(TEXT("Then goes on"), R.Reaches(TEXT("Stand"), R.Enemy->GetStagger()->Settings.Duration));
	TestTrue(TEXT("... to the next attack, the pause over"), R.Reaches(TEXT("Attack"), R.Ability->Cooldown + 1.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorKeepUsingTest, "TypicalShooter.Enemies.Behavior.KeepUsingAbility", ShootingTest::Flags)
bool FEnemiesBehaviorKeepUsingTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesBehaviorAbilityNodesTest;
	UStateTree* Tree = EnemyTreeTest::NewTree();
	UStateTreeState& Root = EnemyTreeTest::RootOf(*Tree);
	Root.AddTask<FEnemyTrackTargetTask>();
	Root.AddTask<FEnemyKeepUsingAbilityTask>().GetInstanceData().Ability = TestEnemyTags::Ability;
	if (!TestTrue(TEXT("The tree compiles"), EnemyTreeTest::Compile(*Tree)))
	{
		return false;
	}
	const FRunningTree R(Tree);
	R.F.Tick(0.3f);
	TestEqual(TEXT("Nobody in reach: not used"), R.Ability->Started, 0);
	R.SpawnPlayer();
	R.F.Tick(0.3f);
	TestEqual(TEXT("Used as soon as it can be"), R.Ability->Started, 1);
	R.Ability->Complete();
	R.F.Tick(R.Ability->Cooldown + 0.3f);
	TestEqual(TEXT("Again after the pause"), R.Ability->Started, 2);
	R.Controller->UnPossess();
	TestEqual(TEXT("Broken with the tree"), R.Ability->Broken, 1);
	return true;
}

#endif
