// Tests for the interaction list in the HUD style (Docs/Features/HudStyle.md R2, R4): row colours, text styling, and
// the restyled widget blueprints (run -run=ImportHudAssets after changing the style).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "UI/Style/HudTextStyle.h"
#include "UI/Widget/InteractionListWidget.h"

namespace HudStyleInteractionListTest
{
	const UTextBlock* FindArchetypeText(const TCHAR* ClassPath, const TCHAR* WidgetName)
	{
		const UWidgetBlueprintGeneratedClass* Class = LoadObject<UWidgetBlueprintGeneratedClass>(nullptr, ClassPath);
		const UWidgetTree* Tree = Class ? Class->GetWidgetTreeArchetype() : nullptr;
		return Tree ? Cast<UTextBlock>(Tree->FindWidget(WidgetName)) : nullptr;
	}

	void CheckStyled(FAutomationTestBase& Test, const TCHAR* ClassPath, const TCHAR* WidgetName, const EHudFont Role, const EHudColor Color)
	{
		const UTextBlock* Text = FindArchetypeText(ClassPath, WidgetName);
		if (!Test.TestNotNull(FString::Printf(TEXT("%s exists"), WidgetName), Text))
		{
			return;
		}
		const FSlateFontInfo Expected = HudStyle::Font(Role);
		Test.TestEqual(FString::Printf(TEXT("%s: style font"), WidgetName), Text->GetFont().FontObject.Get(), Expected.FontObject.Get());
		Test.TestEqual(FString::Printf(TEXT("%s: role size"), WidgetName), Text->GetFont().Size, Expected.Size);
		Test.TestEqual(FString::Printf(TEXT("%s: colour"), WidgetName), Text->GetColorAndOpacity().GetSpecifiedColor(), HudStyle::Color(Color));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleInteractionListTest, "TypicalShooter.HudStyle.InteractionList",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleInteractionListTest::RunTest(const FString& Parameters)
{
	using namespace HudStyleInteractionListTest;
	TestEqual(TEXT("Selected row: interactive"), HudColors::ForInteractionRow(true), HudStyle::Color(EHudColor::Interactive));
	TestEqual(TEXT("Other rows: text"), HudColors::ForInteractionRow(false), HudStyle::Color(EHudColor::Text));

	UTextBlock* Text = NewObject<UTextBlock>();
	HudTextStyle::Apply(*Text, EHudFont::Heading, EHudColor::Danger);
	TestEqual(TEXT("Apply: font"), Text->GetFont().FontObject.Get(), HudStyle::Font(EHudFont::Heading).FontObject.Get());
	TestEqual(TEXT("Apply: typeface"), Text->GetFont().TypefaceFontName, HudStyle::Get().Heading.Typeface);
	TestEqual(TEXT("Apply: colour"), Text->GetColorAndOpacity().GetSpecifiedColor(), HudStyle::Color(EHudColor::Danger));

	CheckStyled(*this, TEXT("/Game/UI/Widgets/Common/Common/Common/BP_InteractionItem.BP_InteractionItem_C"), TEXT("NameText"), EHudFont::Body, EHudColor::Text);
	CheckStyled(*this, TEXT("/Game/UI/Widgets/Common/Common/Common/BP_KeyHint.BP_KeyHint_C"), TEXT("KeyText"), EHudFont::Heading, EHudColor::Interactive);

	// U3: a frame drawn over the list, edges only (Border, no fill), so it neither hides the rows nor changes the layout.
	const FSlateBrush Frame = UInteractionListWidget::MakeFrameBrush();
	TestEqual(TEXT("Frame: edges only"), Frame.DrawAs, ESlateBrushDrawType::Border);
	TestEqual(TEXT("Frame: frame colour"), Frame.TintColor.GetSpecifiedColor(), HudStyle::Color(EHudColor::Frame));
	const UClass* Hint = LoadObject<UClass>(nullptr, TEXT("/Game/UI/Widgets/Common/Common/Common/BP_InteractionHint.BP_InteractionHint_C"));
	const UInteractionListWidget* HintDefaults = Hint ? Cast<UInteractionListWidget>(Hint->GetDefaultObject()) : nullptr;
	if (TestNotNull(TEXT("BP_InteractionHint is an interaction list"), HintDefaults))
	{
		TestTrue(TEXT("BP_InteractionHint draws the frame"), HintDefaults->bDrawFrame);
	}
	return true;
}

#endif
