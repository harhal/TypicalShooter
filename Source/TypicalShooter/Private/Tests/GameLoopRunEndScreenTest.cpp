// Tests for the run's end screen (GameLoop R14, R15): texts in the contract's terms, every controller is told.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunOutcomeNoticeComponent.h"
#include "GameLoop/RunSession.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/Slate/RunEndScreen.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRunEndScreenTest, "TypicalShooter.GameLoop.UI.RunEndScreen", ShootingTest::Flags)
bool FGameLoopRunEndScreenTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Won: the contract's terms change"), RunEndTexts::Title(ERunOutcome::Won).ToString(), FString(TEXT("CONTRACT TERMS AMENDED")));
	TestEqual(TEXT("Lost: the contract terms are extended"), RunEndTexts::Title(ERunOutcome::Lost).ToString(), FString(TEXT("CONTRACT TERMS EXTENDED")));
	TestTrue(TEXT("No outcome: no title"), RunEndTexts::Title(ERunOutcome::None).IsEmpty());
	TestFalse(TEXT("Lost: a subtitle"), RunEndTexts::Subtitle(ERunOutcome::Lost).IsEmpty());
	TestFalse(TEXT("Won: a subtitle"), RunEndTexts::Subtitle(ERunOutcome::Won).IsEmpty());

	const TSharedRef<SRunEndScreen> Screen = SNew(SRunEndScreen).Outcome(ERunOutcome::Lost);
	TestTrue(TEXT("The screen shows the outcome's title"), Screen->GetTitle().EqualTo(RunEndTexts::Title(ERunOutcome::Lost)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRunEndNoticeTest, "TypicalShooter.GameLoop.UI.RunEndNotice", ShootingTest::Flags)
bool FGameLoopRunEndNoticeTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	URunSession* Session = URunSession::Get(F.World);
	if (!TestNotNull(TEXT("Run session"), Session))
	{
		return false;
	}
	Session->SetTravelOverride([](const FString&) {});
	APlayerController* Controller = F.World->SpawnActor<APlayerController>();
	URunOutcomeNoticeComponent* Notice = NewObject<URunOutcomeNoticeComponent>(Controller);
	Notice->RegisterComponent();
	Session->BeginRun();
	F.SpawnWithComponent<UPlayerLifeComponent>()->Die();
	TestEqual(TEXT("The controller is told the outcome"), Notice->GetOutcome(), ERunOutcome::Lost);
	TestFalse(TEXT("No viewport: no screen"), Notice->IsScreenShown());
	return true;
}

#endif
