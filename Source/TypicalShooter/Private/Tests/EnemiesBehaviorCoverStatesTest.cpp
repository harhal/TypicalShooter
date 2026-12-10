// Runs the generated enemy StateTree with an arena cover (enemy tactics R12): under the role state the enemy is Open
// while out of cover, InCover/Hidden at its spot without a token and InCover/Peeking with it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/BuildEnemyStateTreeCommandlet.h"
#include "StateTree.h"
#include "Tests/EnemiesCoverTestFixture.h"

namespace EnemiesBehaviorCoverStatesTest
{
	FString StatesOf(const AEnemyAIController& Controller)
	{
		return FString::JoinBy(Controller.GetActiveStateNames(), TEXT("/"), [](const FName Name) { return Name.ToString(); });
	}

	bool TickUntilState(const ShootingTest::FWorldFixture& F, const AEnemyAIController& Controller, const TCHAR* State, const float Seconds)
	{
		for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += 1.f / 60.f)
		{
			if (Controller.GetActiveStateNames().Contains(FName(State)))
			{
				return true;
			}
			F.Tick(1.f / 60.f);
		}
		return Controller.GetActiveStateNames().Contains(FName(State));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesBehaviorCoverStatesTest, "TypicalShooter.Enemies.Behavior.CoverStates", ShootingTest::Flags)
bool FEnemiesBehaviorCoverStatesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesBehaviorCoverStatesTest;
	UStateTree* Tree = NewObject<UStateTree>(GetTransientPackage());
	if (!TestTrue(TEXT("The enemy tree compiles"), UBuildEnemyStateTreeCommandlet::BuildTree(*Tree)))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Controller->Behavior = Tree;
	S.Controller->UnPossess();
	S.Controller->Possess(S.Enemy);

	{
		const EnemiesCoverTest::FNoTokens NoTokens;
		TestTrue(FString::Printf(TEXT("Walking to cover: Open (%s)"), *StatesOf(*S.Controller)), TickUntilState(F, *S.Controller, TEXT("Open"), 0.5f));
		TestTrue(FString::Printf(TEXT("At the spot without a token: Hidden (%s)"), *StatesOf(*S.Controller)),
			TickUntilState(F, *S.Controller, TEXT("Hidden"), 4.f));
		TestTrue(TEXT("... inside InCover"), S.Controller->GetActiveStateNames().Contains(FName(TEXT("InCover"))));
		TestTrue(TEXT("... under the role state"), S.Controller->GetActiveStateNames().Contains(FName(TEXT("Pressure"))));
	}
	TestTrue(FString::Printf(TEXT("Tokens back: Peeking (%s)"), *StatesOf(*S.Controller)), TickUntilState(F, *S.Controller, TEXT("Peeking"), 3.f));
	F.Tick(0.1f); // the shoot task on Combat ticks before the role state's task sets the pose
	TestTrue(TEXT("Peeking, it fires"), S.Enemy->IsFiring());
	return true;
}

#endif
