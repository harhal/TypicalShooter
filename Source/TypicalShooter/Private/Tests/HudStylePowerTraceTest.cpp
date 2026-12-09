// Tests for power grid links drawn as circuit board traces (Docs/Features/HudStyle.md R5): whole-pixel polyline across
// the shared edge, a 45 degree leg then an axis-aligned one; colours from the HUD style palette.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UI/PowerGrid/PowerGridTrace.h"
#include "UI/Slate/PowerGridOverlay.h"
#include "UI/Style/HudStyle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStylePowerTraceTest, "TypicalShooter.HudStyle.PowerTrace",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStylePowerTraceTest::RunTest(const FString& Parameters)
{
	// Horizontal neighbours: one straight segment between 30% and 70% of the way.
	const TArray<FVector2D> Straight = PowerGridTrace::Route(FVector2D(0.f, 10.f), FVector2D(100.f, 10.f));
	if (TestEqual(TEXT("Straight trace: 2 points"), Straight.Num(), 2))
	{
		TestEqual(TEXT("Starts at 30%"), Straight[0], FVector2D(30.f, 10.f));
		TestEqual(TEXT("Ends at 70%"), Straight[1], FVector2D(70.f, 10.f));
	}

	// A 60 degree neighbour (pointy-top hex): 45 degree leg, then a vertical one.
	const FVector2D From(0.f, 0.f);
	const FVector2D To(50.f, 86.6f);
	const TArray<FVector2D> Bent = PowerGridTrace::Route(From, To);
	if (TestEqual(TEXT("Bent trace: 3 points"), Bent.Num(), 3))
	{
		TestEqual(TEXT("Start snapped to whole pixels"), Bent[0], FVector2D(15.f, 26.f));
		TestEqual(TEXT("End snapped to whole pixels"), Bent[2], FVector2D(35.f, 61.f));
		const FVector2D Leg1 = Bent[1] - Bent[0];
		const FVector2D Leg2 = Bent[2] - Bent[1];
		TestEqual(TEXT("First leg is 45 degrees"), FMath::Abs(Leg1.X), FMath::Abs(Leg1.Y));
		TestTrue(TEXT("Second leg is axis-aligned"), Leg2.X == 0.0 || Leg2.Y == 0.0);
	}

	// Going the other way mirrors the route.
	const TArray<FVector2D> Back = PowerGridTrace::Route(To, From);
	TestEqual(TEXT("Reverse trace: 3 points"), Back.Num(), 3);

	// U2: the drawn trace runs beside the line between the centres, where the faces' spokes lie, not on it.
	for (const TPair<FVector2D, FVector2D>& Link : {TPair<FVector2D, FVector2D>(FVector2D(0.f, 0.f), FVector2D(52.f, 0.f)),
		TPair<FVector2D, FVector2D>(FVector2D(10.f, 20.f), FVector2D(36.f, 65.f))})
	{
		const double Length = FVector2D::Distance(Link.Key, Link.Value);
		const FVector2D Along = (Link.Value - Link.Key) / Length;
		const TArray<FVector2D> Beside = PowerGridTrace::RouteBeside(Link.Key, Link.Value);
		for (const FVector2D& Point : Beside)
		{
			const FVector2D Offset = Point - Link.Key;
			const double FromLine = FMath::Abs(Offset.X * Along.Y - Offset.Y * Along.X);
			TestTrue(FString::Printf(TEXT("Point %s clear of the spoke line (%.1f px)"), *Point.ToString(), FromLine), FromLine >= 0.1 * Length);
			TestTrue(TEXT("Still near the shared face"), FromLine <= 0.3 * Length);
			TestEqual(TEXT("Whole pixels"), Point, FVector2D(FMath::RoundToDouble(Point.X), FMath::RoundToDouble(Point.Y)));
		}
		const double Middle = FVector2D::DotProduct((Beside[0] + Beside.Last()) * 0.5 - Link.Key, Along);
		TestTrue(TEXT("Centred on the shared face"), FMath::Abs(Middle - Length * 0.5) <= 1.5);
	}

	TestEqual(TEXT("Powered: player colour"), PowerGridOverlay::PoweredColor(), HudStyle::Color(EHudColor::Player));
	TestEqual(TEXT("Unpowered: dim"), PowerGridOverlay::UnpoweredColor(), HudStyle::Color(EHudColor::TextDim));
	TestEqual(TEXT("Slot marks: interactive"), PowerGridOverlay::SlotColor(), HudStyle::Color(EHudColor::Interactive));
	return true;
}

#endif
