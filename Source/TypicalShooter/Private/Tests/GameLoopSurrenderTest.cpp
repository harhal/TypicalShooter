// Tests for leaving the shift (GameLoop R16): a confirmed surrender counts as a death, a cancelled one changes nothing.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunSession.h"
#include "GameLoop/SurrenderComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/Slate/SurrenderDialog.h"

namespace GameLoopSurrenderTest
{
	struct FPlayer
	{
		UPlayerLifeComponent* Life = nullptr;
		USurrenderComponent* Surrender = nullptr;
	};

	/** A possessed pawn with a life component, its controller with a surrender component; Run: a run is on. */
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
		Controller->Possess(Pawn);
		return P;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSurrenderConfirmTest, "TypicalShooter.GameLoop.Surrender.ConfirmCountsAsDeath", ShootingTest::Flags)
bool FGameLoopSurrenderConfirmTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSurrenderTest;
	TestEqual(TEXT("The warning"), SurrenderTexts::Warning().ToString(), FString(TEXT("ALL LOOT FOUND WILL BE LOST")));
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F, true);
	TestTrue(TEXT("Alive in a run: may surrender"), P.Surrender->CanSurrender());
	P.Surrender->ToggleDialog();
	TestTrue(TEXT("The key opens the dialog"), P.Surrender->IsDialogOpen());
	TestFalse(TEXT("Opening alone changes nothing"), P.Life->IsDead());
	P.Surrender->Confirm();
	TestFalse(TEXT("Confirming closes the dialog"), P.Surrender->IsDialogOpen());
	TestTrue(TEXT("A surrender counts as a death"), P.Life->IsDead());
	TestEqual(TEXT("The only player gave up: lost"), URunSession::Get(F.World)->GetOutcome(), ERunOutcome::Lost);
	P.Surrender->OpenDialog();
	TestFalse(TEXT("Dead: no dialog"), P.Surrender->IsDialogOpen());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSurrenderCancelTest, "TypicalShooter.GameLoop.Surrender.CancelKeepsPlaying", ShootingTest::Flags)
bool FGameLoopSurrenderCancelTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSurrenderTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F, true);
	P.Surrender->OpenDialog();
	P.Surrender->Cancel();
	TestFalse(TEXT("Cancelling closes the dialog"), P.Surrender->IsDialogOpen());
	TestFalse(TEXT("Cancelling keeps the player alive"), P.Life->IsDead());
	P.Surrender->ToggleDialog();
	P.Surrender->ToggleDialog();
	TestFalse(TEXT("The key again closes the dialog"), P.Surrender->IsDialogOpen());
	P.Surrender->Confirm();
	TestFalse(TEXT("Confirming a closed dialog does nothing"), P.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopSurrenderOutsideRunTest, "TypicalShooter.GameLoop.Surrender.OnlyInRun", ShootingTest::Flags)
bool FGameLoopSurrenderOutsideRunTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopSurrenderTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F, false);
	TestFalse(TEXT("No run: may not surrender"), P.Surrender->CanSurrender());
	P.Surrender->OpenDialog();
	TestFalse(TEXT("No run: no dialog"), P.Surrender->IsDialogOpen());
	return true;
}

#endif
