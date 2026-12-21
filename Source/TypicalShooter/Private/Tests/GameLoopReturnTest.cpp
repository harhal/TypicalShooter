// Tests for the way back to the lobby (GameLoop R14, R15): RunEndDelay seconds after the outcome, once.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunSession.h"
#include "Tests/ShootingTestFixture.h"

namespace GameLoopReturnTest
{
	const TCHAR* TestLobby = TEXT("/Game/Test/Lvl_TestLobby.Lvl_TestLobby");

	/** Sets the lobby and the delay for one test, restores them after. */
	struct FSettingsScope
	{
		UGameLoopSettings* Settings = GetMutableDefault<UGameLoopSettings>();
		FSoftObjectPath OldLobby = Settings->LobbyMap;
		float OldDelay = Settings->RunEndDelay;

		FSettingsScope(const TCHAR* Lobby, const float Delay)
		{
			Settings->LobbyMap = FSoftObjectPath(Lobby);
			Settings->RunEndDelay = Delay;
		}

		~FSettingsScope()
		{
			Settings->LobbyMap = OldLobby;
			Settings->RunEndDelay = OldDelay;
		}
	};

	/** A run session whose travel is recorded instead of done. */
	TSharedRef<TArray<FString>> RecordTravel(URunSession& Session)
	{
		TSharedRef<TArray<FString>> Travels = MakeShared<TArray<FString>>();
		Session.SetTravelOverride([Travels](const FString& URL) { Travels->Add(URL); });
		return Travels;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopReturnAfterDelayTest, "TypicalShooter.GameLoop.Outcome.ReturnsAfterDelay", ShootingTest::Flags)
bool FGameLoopReturnAfterDelayTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopReturnTest;
	const FSettingsScope Scope(TestLobby, 2.f);
	const ShootingTest::FWorldFixture F(true);
	URunSession* Session = URunSession::Get(F.World);
	if (!TestNotNull(TEXT("Run session"), Session))
	{
		return false;
	}
	const TSharedRef<TArray<FString>> Travels = RecordTravel(*Session);
	TestTrue(TEXT("With a lobby the run returns there"), Session->WillReturnToLobby());
	Session->BeginRun();
	F.SpawnWithComponent<UPlayerLifeComponent>()->Die();
	TestEqual(TEXT("Lost"), Session->GetOutcome(), ERunOutcome::Lost);

	F.Tick(1.5f);
	TestEqual(TEXT("The end screen shows first"), Travels->Num(), 0);
	F.Tick(1.f);
	if (TestEqual(TEXT("Then the players go to the lobby, once"), Travels->Num(), 1))
	{
		TestEqual(TEXT("To the lobby map"), (*Travels)[0], FString(TEXT("/Game/Test/Lvl_TestLobby")));
	}
	F.Tick(3.f);
	TestEqual(TEXT("Only once"), Travels->Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopReturnWithoutLobbyTest, "TypicalShooter.GameLoop.Outcome.StaysWithoutLobby", ShootingTest::Flags)
bool FGameLoopReturnWithoutLobbyTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopReturnTest;
	const FSettingsScope Scope(TEXT(""), 1.f);
	const ShootingTest::FWorldFixture F(true);
	URunSession* Session = URunSession::Get(F.World);
	if (!TestNotNull(TEXT("Run session"), Session))
	{
		return false;
	}
	const TSharedRef<TArray<FString>> Travels = RecordTravel(*Session);
	TestFalse(TEXT("No lobby: no return"), Session->WillReturnToLobby());
	Session->BeginRun();
	Session->WinRun();
	F.Tick(2.f);
	TestEqual(TEXT("No lobby: no travel"), Travels->Num(), 0);
	return true;
}

#endif
