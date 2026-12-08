// Tests for attack tokens by enemy level (no world): the group's highest level adds tokens over the size-based count
// (Run R10).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Coordination/EnemyGroupCoordinator.h"
#include "Enemies/Coordination/EnemyTokenCount.h"

namespace RunCoordinationTest
{
	/** Tokens held after one update of a group of Size members that all can attack, at Levels (by member). */
	int32 TokensHeld(const TArray<int32>& Levels)
	{
		FEnemyGroupCoordinator Coordinator;
		TArray<FEnemyGroupMemberInput> Members;
		for (int32 Index = 0; Index < Levels.Num(); ++Index)
		{
			FEnemyGroupMemberInput& Member = Members.AddDefaulted_GetRef();
			Member.Id = Index;
			Member.Location = FVector(1000.f, 0.f, 0.f).RotateAngleAxis(36.f * Index, FVector::UpVector);
			Member.bCanAttack = true;
			Member.Level = Levels[Index];
		}
		Coordinator.Update(0.f, FVector::ZeroVector, 0.f, Members, *GetDefault<UEnemyCoordinationSettings>());
		int32 Held = 0;
		for (const FEnemyGroupMemberInput& Member : Members)
		{
			Held += Coordinator.HasToken(Member.Id) ? 1 : 0;
		}
		return Held;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunCoordinationTokensByLevelTest, "TypicalShooter.Run.Coordination.TokensByLevel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FRunCoordinationTokensByLevelTest::RunTest(const FString& Parameters)
{
	using namespace RunCoordinationTest;
	FEnemyTokenCountSettings Counts;
	Counts.TokenFraction = 0.4f;
	Counts.MinTokens = 1;
	Counts.MaxTokens = 3;
	TestEqual(TEXT("No bonus: as before"), EnemyCoordination::TokenCount(10, Counts, 0), 3);
	TestEqual(TEXT("Bonus goes over MaxTokens"), EnemyCoordination::TokenCount(10, Counts, 2), 5);
	TestEqual(TEXT("Never more than the group"), EnemyCoordination::TokenCount(3, Counts, 5), 3);
	TestEqual(TEXT("Empty group: none"), EnemyCoordination::TokenCount(0, Counts, 2), 0);

	const UEnemyLevelSettings* Levels = GetDefault<UEnemyLevelSettings>();
	TestEqual(TEXT("No bonus at level 1"), Levels->GetTokenBonus(1), 0);
	TestTrue(TEXT("A bonus by level 100"), Levels->GetTokenBonus(100) > 0);

	TArray<int32> Weak;
	Weak.Init(1, 10);
	TArray<int32> OneStrong = Weak;
	OneStrong[4] = 100;
	const int32 Base = TokensHeld(Weak);
	TestEqual(TEXT("Level 1 group: the size-based count"), Base, GetDefault<UEnemyCoordinationSettings>()->GetTokenCount(10));
	TestEqual(TEXT("The group's highest level adds its bonus"), TokensHeld(OneStrong), Base + Levels->GetTokenBonus(100));
	return true;
}

#endif
