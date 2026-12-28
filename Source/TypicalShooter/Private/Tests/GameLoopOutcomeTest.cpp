// Tests for the run's outcome (GameLoop R14, R15): all players dead = lost, the last level left = won.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunSession.h"
#include "Tests/ShootingTestFixture.h"

namespace GameLoopOutcomeTest
{
	struct FSession
	{
		const ShootingTest::FWorldFixture& F;
		URunSession* Session = nullptr;
		TSharedRef<TArray<ERunOutcome>> Decided = MakeShared<TArray<ERunOutcome>>();

		explicit FSession(const ShootingTest::FWorldFixture& InF)
			: F(InF)
			, Session(URunSession::Get(InF.World))
		{
			if (Session)
			{
				Session->GetOutcomeDelegate().AddLambda([Decided = Decided](const ERunOutcome Outcome) { Decided->Add(Outcome); });
			}
		}

		UPlayerLifeComponent* SpawnPlayer() const { return F.SpawnWithComponent<UPlayerLifeComponent>(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopOutcomeAllDeadFailsTest, "TypicalShooter.GameLoop.Outcome.AllDeadFails", ShootingTest::Flags)
bool FGameLoopOutcomeAllDeadFailsTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopOutcomeTest;
	const ShootingTest::FWorldFixture F(true);
	const FSession S(F);
	if (!TestNotNull(TEXT("The world has a run session"), S.Session))
	{
		return false;
	}
	UPlayerLifeComponent* First = S.SpawnPlayer();
	S.Session->BeginRun();
	UPlayerLifeComponent* Second = S.SpawnPlayer();
	TestTrue(TEXT("A player present at the run's start is mortal"), First->IsMortal());
	TestTrue(TEXT("A player joining later is mortal"), Second->IsMortal());

	First->Die();
	Second->Die();
	TestEqual(TEXT("All dead: lost"), S.Session->GetOutcome(), ERunOutcome::Lost);
	TestEqual(TEXT("Decided once"), S.Decided->Num(), 1);
	S.Session->WinRun();
	TestEqual(TEXT("A decided outcome stays"), S.Session->GetOutcome(), ERunOutcome::Lost);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopOutcomeOneAliveContinuesTest, "TypicalShooter.GameLoop.Outcome.OneAliveContinues", ShootingTest::Flags)
bool FGameLoopOutcomeOneAliveContinuesTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopOutcomeTest;
	const ShootingTest::FWorldFixture F(true);
	const FSession S(F);
	if (!TestNotNull(TEXT("The world has a run session"), S.Session))
	{
		return false;
	}
	S.Session->BeginRun();
	UPlayerLifeComponent* First = S.SpawnPlayer();
	S.SpawnPlayer();
	First->Die();
	TestEqual(TEXT("One alive: the run goes on"), S.Session->GetOutcome(), ERunOutcome::None);
	TestEqual(TEXT("Nothing decided"), S.Decided->Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopOutcomeLeavingWinsTest, "TypicalShooter.GameLoop.Outcome.LeavingWins", ShootingTest::Flags)
bool FGameLoopOutcomeLeavingWinsTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopOutcomeTest;
	const ShootingTest::FWorldFixture F(true);
	const FSession S(F);
	if (!TestNotNull(TEXT("The world has a run session"), S.Session))
	{
		return false;
	}
	UPlayerLifeComponent* Player = S.SpawnPlayer();
	TestFalse(TEXT("No run: not mortal"), Player->IsMortal());
	Player->Die();
	TestEqual(TEXT("No run: a death decides nothing"), S.Session->GetOutcome(), ERunOutcome::None);

	S.Session->BeginRun();
	S.Session->WinRun();
	TestEqual(TEXT("The last level left: won"), S.Session->GetOutcome(), ERunOutcome::Won);
	TestEqual(TEXT("Decided once"), S.Decided->Num(), 1);
	return true;
}

#endif
