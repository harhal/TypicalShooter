// Tests for the pixel crosshair (Docs/Features/HudStyle.md R4): four whole-pixel strokes around a gap, centred in a
// square of odd size, painted in the player's colour.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UI/Slate/PixelCrosshair.h"
#include "UI/Style/HudStyle.h"
#include "UI/Widget/CrosshairWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleCrosshairTest, "TypicalShooter.HudStyle.Crosshair",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleCrosshairTest::RunTest(const FString& Parameters)
{
	FPixelCrosshairShape Shape;
	Shape.Gap = 3;
	Shape.Length = 5;
	Shape.Thickness = 2;
	Shape.bCenterDot = false;

	// Square side: two arms + two gaps + the centre column (thickness).
	TestEqual(TEXT("Size"), PixelCrosshair::Size(Shape), 2 * (3 + 5) + 2);

	const TArray<FSlateRect> Rects = PixelCrosshair::Rects(Shape);
	TestEqual(TEXT("Four strokes"), Rects.Num(), 4);
	if (Rects.Num() == 4)
	{
		// Left stroke: x 0..5, centred vertically on the 2 px centre (y 8..10).
		TestEqual(TEXT("Left stroke"), Rects[0], FSlateRect(0.f, 8.f, 5.f, 10.f));
		TestEqual(TEXT("Right stroke"), Rects[1], FSlateRect(13.f, 8.f, 18.f, 10.f));
		TestEqual(TEXT("Top stroke"), Rects[2], FSlateRect(8.f, 0.f, 10.f, 5.f));
		TestEqual(TEXT("Bottom stroke"), Rects[3], FSlateRect(8.f, 13.f, 10.f, 18.f));
	}
	Shape.bCenterDot = true;
	const TArray<FSlateRect> WithDot = PixelCrosshair::Rects(Shape);
	TestEqual(TEXT("Centre dot is the fifth rect"), WithDot.Num(), 5);
	if (WithDot.Num() == 5)
	{
		TestEqual(TEXT("Centre dot"), WithDot[4], FSlateRect(8.f, 8.f, 10.f, 10.f));
	}

	UCrosshairWidget* Widget = NewObject<UCrosshairWidget>();
	TestEqual(TEXT("Widget paints in the player's colour"), Widget->GetColor(), HudStyle::Color(EHudColor::Player));
	const TSharedRef<SWidget> Slate = Widget->TakeWidget();
	Slate->SlatePrepass(1.f);
	const float Side = static_cast<float>(PixelCrosshair::Size(Widget->Shape));
	TestEqual(TEXT("Widget desired width = shape size"), static_cast<float>(Slate->GetDesiredSize().X), Side);
	TestEqual(TEXT("Widget desired height = shape size"), static_cast<float>(Slate->GetDesiredSize().Y), Side);
	return true;
}

#endif
