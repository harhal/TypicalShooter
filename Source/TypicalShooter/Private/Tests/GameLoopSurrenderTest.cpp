// Tests for leaving the shift (GameLoop R16) through the pause menu (R17): a confirmed clock out counts as a death, a
// cancelled one changes nothing, quitting goes through the quit hook.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/PauseMenuComponent.h"
#include "GameLoop/RunSession.h"
#include "GameLoop/SurrenderComponent.h"
#include "Tests/ShootingTestFixture.h"

namespace GameLoopSurrenderTest
{
	struct FPlayer
	{
		UPlayerLifeComponent* Life = nullptr;
		USurrenderComponent* Surrender = nullptr;
		UPauseMenuComponent* Menu = nullptr;
	};

	/** A possessed pawn with a life component, its controller with surrender and pause menu components; Run: a run is on. */
	FPlayer Spawn(const ShootingTest::FWorldFixture& F, const bool bRun)
	{
		if (bRun)
		{
			URunSession::Get(F.World)->BeginRun();
		}
		FPlayer P;
		APawn* Pawn = F.World->SpawnActor<ADefaultPawn>();
		P.Life = NewObject<UPlayerLifeComponent>(Pawn);
		P.Life->RegisterComponent();
		APlayerController* Controller = F.World->SpawnActor<APlayerController>();
		P.Surrender = NewObject<USurrenderComponent>(Controller);
		P.Surrender->RegisterComponent();
		P.Menu = NewObject<UPauseMenuComponent>(Controller);
		P.Menu->RegisterComponent();
		Controller->Possess(Pawn);
		return P;
	}

	/** Opens the menu and picks Clock out (the confirmation page). */
	void PickClockOut(const FPlayer& P)
	{
		P.Menu->Open();
		P.Menu->HoverItem(EPauseMenuItem::ClockOut);
		P.Menu->Confirm();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSurrenderConfirmTest, "TypicalShooter.GameLoop.Surrender.ConfirmCountsAsDeath", ShootingTest::Flags)
bool FGameLoopSurrenderConfirmTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSurrenderTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F, true);
	TestTrue(TEXT("Alive in a run: may surrender"), P.Surrender->CanSurrender());
	P.Menu->Toggle();
	TestTrue(TEXT("The key opens the menu"), P.Menu->IsOpen());
	const AController* Controller = P.Life->GetOwner<APawn>()->GetController();
	TestTrue(TEXT("Open: the player stands still"), Controller->IsMoveInputIgnored() && Controller->IsLookInputIgnored());
	TestTrue(TEXT("In a run the menu has clock out"), P.Menu->GetState().Items.Contains(EPauseMenuItem::ClockOut));
	P.Menu->Close();
	PickClockOut(P);
	TestTrue(TEXT("Clock out asks to confirm"), P.Menu->GetState().Page == EPauseMenuPage::ConfirmClockOut);
	TestFalse(TEXT("Asking alone changes nothing"), P.Life->IsDead());
	P.Menu->Confirm();
	TestFalse(TEXT("Confirming closes the menu"), P.Menu->IsOpen());
	TestTrue(TEXT("A surrender counts as a death"), P.Life->IsDead());
	TestEqual(TEXT("The only player gave up: lost"), URunSession::Get(F.World)->GetOutcome(), ERunOutcome::Lost);
	P.Menu->Open();
	TestFalse(TEXT("Dead: no clock out"), P.Menu->GetState().Items.Contains(EPauseMenuItem::ClockOut));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSurrenderCancelTest, "TypicalShooter.GameLoop.Surrender.CancelKeepsPlaying", ShootingTest::Flags)
bool FGameLoopSurrenderCancelTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSurrenderTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F, true);
	PickClockOut(P);
	P.Menu->Cancel();
	TestTrue(TEXT("Cancelling goes back to the items"), P.Menu->IsOpen() && P.Menu->GetState().Page == EPauseMenuPage::Items);
	P.Menu->Cancel();
	TestFalse(TEXT("Cancelling again closes the menu"), P.Menu->IsOpen());
	const AController* Controller = P.Life->GetOwner<APawn>()->GetController();
	TestFalse(TEXT("Closed: the player moves again"), Controller->IsMoveInputIgnored() || Controller->IsLookInputIgnored());
	TestFalse(TEXT("Cancelling keeps the player alive"), P.Life->IsDead());
	P.Menu->Toggle();
	P.Menu->Toggle();
	TestFalse(TEXT("The key again closes the menu"), P.Menu->IsOpen());
	P.Menu->Confirm();
	TestFalse(TEXT("Confirming a closed menu does nothing"), P.Life->IsDead());
	P.Menu->Open();
	for (int32 Press = P.Menu->GetState().Items.IndexOfByKey(EPauseMenuItem::ClockOut); Press > 0; --Press)
	{
		P.Menu->Navigate(1);
	}
	P.Menu->Confirm();
	TestTrue(TEXT("Down to it: clock out asks"), P.Menu->GetState().Page == EPauseMenuPage::ConfirmClockOut);
	P.Menu->Close();
	P.Menu->Open();
	TestTrue(TEXT("Reopened: the items, resume selected"), P.Menu->GetState().Page == EPauseMenuPage::Items
		&& P.Menu->GetState().GetSelectedItem() == EPauseMenuItem::Resume);
	P.Menu->ActivateItem(EPauseMenuItem::Resume);
	TestFalse(TEXT("Resume closes the menu"), P.Menu->IsOpen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSurrenderOutsideRunTest, "TypicalShooter.GameLoop.Surrender.OnlyInRun", ShootingTest::Flags)
bool FGameLoopSurrenderOutsideRunTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSurrenderTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F, false);
	TestFalse(TEXT("No run: may not surrender"), P.Surrender->CanSurrender());
	P.Menu->Open();
	TestTrue(TEXT("No run: the menu opens"), P.Menu->IsOpen());
	TestFalse(TEXT("No run: no clock out"), P.Menu->GetState().Items.Contains(EPauseMenuItem::ClockOut));
	P.Surrender->ClockOut();
	TestFalse(TEXT("No run: clocking out does nothing"), P.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopPauseMenuQuitTest, "TypicalShooter.GameLoop.Surrender.QuitLeavesGame", ShootingTest::Flags)
bool FGameLoopPauseMenuQuitTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSurrenderTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F, true);
	int32 Quits = 0;
	P.Menu->SetQuitOverride([&Quits] { ++Quits; });
	P.Menu->Open();
	P.Menu->ActivateItem(EPauseMenuItem::Quit);
	TestEqual(TEXT("Quit leaves the game once"), Quits, 1);
	TestFalse(TEXT("Quit closes the menu"), P.Menu->IsOpen());
	return true;
}

#endif
