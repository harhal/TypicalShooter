// Tests for the readability of small HUD text (Docs/Features/HudStyle.md, R-U1): the small font roles are big enough,
// small text has a dark outline against busy backgrounds, the text colours contrast with the panel, and the item info
// panel uses the bigger roles.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "SlateTreeTestUtils.h"
#include "UI/Slate/InventoryItemInfo.h"
#include "UI/Style/HudStyle.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/Text/STextBlock.h"

namespace HudStyleReadabilityTest
{
	/** WCAG relative luminance of a linear colour. */
	double Luminance(const FLinearColor& Color)
	{
		return 0.2126 * Color.R + 0.7152 * Color.G + 0.0722 * Color.B;
	}

	double Contrast(const FLinearColor& A, const FLinearColor& B)
	{
		const double High = FMath::Max(Luminance(A), Luminance(B));
		const double Low = FMath::Min(Luminance(A), Luminance(B));
		return (High + 0.05) / (Low + 0.05);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleReadabilityTest, "TypicalShooter.HudStyle.Readability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleReadabilityTest::RunTest(const FString& Parameters)
{
	using namespace HudStyleReadabilityTest;
	const UHudStyleSettings& Settings = HudStyle::Get();
	TestTrue(TEXT("Tiny text is at least 14 px (the pixel font is narrow)"), Settings.Tiny.Size >= 14);
	TestTrue(TEXT("Small text is at least 16 px"), Settings.Small.Size >= 16);
	TestTrue(TEXT("Body text is not smaller than small"), Settings.Body.Size >= Settings.Small.Size);

	for (const EHudFont Role : {EHudFont::Tiny, EHudFont::Small})
	{
		const FSlateFontInfo Font = HudStyle::Font(Role);
		TestTrue(FString::Printf(TEXT("Role %d: outlined"), int32(Role)), Font.OutlineSettings.OutlineSize >= 1);
		TestTrue(FString::Printf(TEXT("Role %d: a dark outline"), int32(Role)), Luminance(Font.OutlineSettings.OutlineColor) < 0.02);
	}

	const FLinearColor Panel = HudStyle::Color(EHudColor::Panel);
	TestTrue(TEXT("Text contrasts strongly with the panel"), Contrast(HudStyle::Color(EHudColor::Text), Panel) >= 10.0);
	TestTrue(TEXT("Dim text still reads on the panel"), Contrast(HudStyle::Color(EHudColor::TextDim), Panel) >= 4.5);

	const TSharedRef<SInventoryItemInfo> Info = SNew(SInventoryItemInfo);
	TArray<TSharedRef<SWidget>> Texts;
	SlateTreeTestUtils::CollectOfType(Info, TEXT("STextBlock"), Texts);
	if (TestTrue(TEXT("Name, rarity and description texts"), Texts.Num() >= 3))
	{
		TestEqual(TEXT("Description: body size"), StaticCastSharedRef<STextBlock>(Texts[2])->GetFont().Size, HudStyle::Font(EHudFont::Body).Size);
	}
	return true;
}

// The item info panel keeps its width and wraps a long description into lines (InventoryUI, D1 follow-up): a text that
// only auto-wraps grows as wide as its longest line when nothing limits the width.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleItemInfoWrapTest, "TypicalShooter.HudStyle.ItemInfoWraps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleItemInfoWrapTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SInventoryItemInfo> Info = SNew(SInventoryItemInfo).IconSize(64.f).InfoWidth(300.f);
	Info->SetCount(1);
	Info->SetName(FText::FromString(TEXT("Damage Amplifier")));
	Info->SetDescription(FText::FromString(FString::Printf(TEXT("%s"),
		TEXT("Adds damage to the weapon slot when it gets enough power from the grid around it, more with every step."))));
	Info->SlatePrepass(1.f);
	const FVector2D Short = Info->GetDesiredSize();
	TestTrue(FString::Printf(TEXT("Width stays at 300 (%.0f)"), Short.X), FMath::IsNearlyEqual(Short.X, 300.f, 1.f));

	Info->SetDescription(FText::FromString(FString::ChrN(10, TEXT('a')) + TEXT(" ") + FString::ChrN(10, TEXT('b')) + TEXT(" ")
		+ TEXT("Adds damage to the weapon slot when it gets enough power from the grid around it, more with every step. ")
		+ TEXT("Adds damage to the weapon slot when it gets enough power from the grid around it, more with every step.")));
	Info->SlatePrepass(1.f);
	const FVector2D Long = Info->GetDesiredSize();
	TestTrue(FString::Printf(TEXT("A longer description keeps the width (%.0f)"), Long.X), FMath::IsNearlyEqual(Long.X, 300.f, 1.f));
	TestTrue(FString::Printf(TEXT("A longer description wraps into more lines (%.0f > %.0f)"), Long.Y, Short.Y), Long.Y > Short.Y);
	return true;
}

#endif
