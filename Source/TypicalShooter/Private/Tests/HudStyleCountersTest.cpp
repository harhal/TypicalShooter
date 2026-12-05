// Tests for the HUD counters in the HUD style (Docs/Features/HudStyle.md R1, R2, R4): health colour by fraction, the
// health / ammo counters use the style's counter font and the player's colour.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "UI/Widget/AmmoCounterWidget.h"
#include "UI/Widget/HealthCounterWidget.h"
#include "Widgets/Text/STextBlock.h"

namespace HudStyleCountersTest
{
	TSharedPtr<STextBlock> BuildText(UWidget& Widget)
	{
		const TSharedRef<SWidget> Slate = Widget.TakeWidget();
		return Slate->GetType() == TEXT("STextBlock") ? StaticCastSharedRef<STextBlock>(Slate) : TSharedPtr<STextBlock>();
	}

	void CheckCounterFont(FAutomationTestBase& Test, UWidget& Widget, const TCHAR* Name)
	{
		const TSharedPtr<STextBlock> Text = BuildText(Widget);
		if (Test.TestTrue(FString::Printf(TEXT("%s builds a text block"), Name), Text.IsValid()))
		{
			const FSlateFontInfo Expected = HudStyle::Font(EHudFont::Counter);
			Test.TestEqual(FString::Printf(TEXT("%s: style font"), Name), Text->GetFont().FontObject.Get(), Expected.FontObject.Get());
			Test.TestEqual(FString::Printf(TEXT("%s: counter size"), Name), Text->GetFont().Size, Expected.Size);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleCountersTest, "TypicalShooter.HudStyle.Counters",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleCountersTest::RunTest(const FString& Parameters)
{
	const float Low = HudStyle::Get().LowHealthFraction;
	TestTrue(TEXT("Low health threshold is a fraction"), Low > 0.f && Low < 1.f);
	TestEqual(TEXT("Full health: player colour"), HudColors::ForHealth(100.f, 100.f), HudStyle::Color(EHudColor::Player));
	TestEqual(TEXT("Just above the threshold: player colour"), HudColors::ForHealth(Low * 100.f + 1.f, 100.f), HudStyle::Color(EHudColor::Player));
	TestEqual(TEXT("At the threshold: danger"), HudColors::ForHealth(Low * 100.f, 100.f), HudStyle::Color(EHudColor::Danger));
	TestEqual(TEXT("Empty: danger"), HudColors::ForHealth(0.f, 100.f), HudStyle::Color(EHudColor::Danger));
	TestEqual(TEXT("No max health: dim"), HudColors::ForHealth(0.f, 0.f), HudStyle::Color(EHudColor::TextDim));

	HudStyleCountersTest::CheckCounterFont(*this, *NewObject<UHealthCounterWidget>(), TEXT("Health counter"));
	HudStyleCountersTest::CheckCounterFont(*this, *NewObject<UAmmoCounterWidget>(), TEXT("Ammo counter"));
	return true;
}

#endif
