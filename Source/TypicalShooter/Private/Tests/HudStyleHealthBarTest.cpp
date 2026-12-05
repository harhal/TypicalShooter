// Tests for the health bar of the HUD health counter (Docs/Features/HudStyle.md R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Shooting/HealthDisplay.h"
#include "SlateTreeTestUtils.h"
#include "UI/Widget/HealthCounterWidget.h"
#include "Widgets/Notifications/SProgressBar.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleHealthBarTest, "TypicalShooter.HudStyle.HealthBar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleHealthBarTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Half"), HealthDisplay::GetFraction(50.f, 100.f), 0.5f);
	TestEqual(TEXT("Overheal clamps to full"), HealthDisplay::GetFraction(150.f, 100.f), 1.f);
	TestEqual(TEXT("Negative clamps to empty"), HealthDisplay::GetFraction(-5.f, 100.f), 0.f);
	TestEqual(TEXT("No max: empty"), HealthDisplay::GetFraction(10.f, 0.f), 0.f);

	UHealthCounterWidget* Counter = NewObject<UHealthCounterWidget>();
	const TSharedRef<SWidget> Built = Counter->TakeWidget();
	TestTrue(TEXT("The counter has a bar"), SlateTreeTestUtils::FindFirst<SProgressBar>(Built, TEXT("SProgressBar")).IsValid());
	TestTrue(TEXT("The counter still has its text"), SlateTreeTestUtils::FindFirst<SWidget>(Built, TEXT("STextBlock")).IsValid());
	TestEqual(TEXT("No pawn: empty bar"), Counter->GetBarPercent().Get(-1.f), 0.f);
	return true;
}

#endif
