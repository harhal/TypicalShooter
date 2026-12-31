// Geometry of the inventory screen (InventoryUI R-S1, R-S2): the panels use the grid's empty corners and cover no cell.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "InventoryTestFixture.h"
#include "UI/InventoryGridFit.h"
#include "UI/InventoryScreenLayout.h"
#include "UI/InventoryCellMetrics.h"

namespace InventoryScreenLayoutTest
{
	/** Even-odd rule: the panels are not convex. */
	bool IsInside(const TArray<FVector2D>& Polygon, const FVector2D& Point)
	{
		bool bInside = false;
		for (int32 Index = 0; Index < Polygon.Num(); ++Index)
		{
			const FVector2D& A = Polygon[Index];
			const FVector2D& B = Polygon[(Index + 1) % Polygon.Num()];
			if ((A.Y > Point.Y) != (B.Y > Point.Y) && Point.X < A.X + (Point.Y - A.Y) / (B.Y - A.Y) * (B.X - A.X))
			{
				bInside = !bInside;
			}
		}
		return bInside;
	}

	TArray<FVector2D> CornersOf(const FSlateRect& Rect)
	{
		return {FVector2D(Rect.Left, Rect.Top), FVector2D(Rect.Right, Rect.Top), FVector2D(Rect.Right, Rect.Bottom), FVector2D(Rect.Left, Rect.Bottom)};
	}

	TArray<FVector2D> HexCorners(const FVector2D& Center, const float HexSize)
	{
		TArray<FVector2D> Corners;
		for (int32 Corner = 0; Corner < 6; ++Corner)
		{
			const float Angle = FMath::DegreesToRadians(60.f * Corner - 30.f);
			Corners.Add(Center + HexSize * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)));
		}
		return Corners;
	}

	bool Overlap(const FSlateRect& A, const FSlateRect& B)
	{
		return A.Left < B.Right && B.Left < A.Right && A.Top < B.Bottom && B.Top < A.Bottom;
	}

	void Check(FAutomationTestBase& Test, const FVector2D& Size, const int32 Radius, const bool bContainer)
	{
		const FInventoryScreenLayout Layout = FInventoryScreenLayout::Make(Size, Radius, bContainer);
		const FString Where = FString::Printf(TEXT(" (%dx%d, radius %d)"), FMath::RoundToInt(Size.X), FMath::RoundToInt(Size.Y), Radius);
		const FVector2D GridCenter = Layout.Grid.GetCenter();
		const FVector2D GridSize = InventoryGridFit::GetGridSize(Radius, Layout.HexSize);
		Test.TestTrue(TEXT("The grid is centred") + Where, FMath::IsNearlyEqual(GridCenter.X, Size.X * 0.5, 0.5));
		Test.TestTrue(TEXT("The grid fits its box") + Where, GridSize.X <= Layout.Grid.GetSize().X + 0.5 && GridSize.Y <= Layout.Grid.GetSize().Y + 0.5);

		TArray<FVector2D> CellPoints;
		for (int32 N = 0; N < UHhGridFunctions::GetHexSpiralLength(Radius); ++N)
		{
			const FVector2D Cell = FInventoryCellMetrics(Layout.HexSize).GetCellCenter(UHhGridFunctions::MakeHexAxialCoordFromSpiral(N), GridCenter * 2.0);
			CellPoints.Append(HexCorners(Cell, Layout.HexSize));
		}
		for (int32 Index = 0; Index < static_cast<int32>(EInventoryPanel::Count); ++Index)
		{
			const EInventoryPanel Panel = static_cast<EInventoryPanel>(Index);
			const TArray<FVector2D>& Outline = Layout.GetPanel(Panel);
			const FString Name = FString::Printf(TEXT("Panel %d"), Index) + Where;
			Test.TestFalse(Name + TEXT(": covers no cell"), CellPoints.ContainsByPredicate([&Outline](const FVector2D& Point) { return IsInside(Outline, Point); }));
			Test.TestFalse(Name + TEXT(": content inside"), CornersOf(Layout.GetContent(Panel)).ContainsByPredicate([&Outline](const FVector2D& Point) { return !IsInside(Outline, Point); }));
			for (int32 Corner = 1; Corner + 1 < Outline.Num(); ++Corner)
			{
				Test.TestTrue(Name + TEXT(": a fan from its first point fills it"),
					FVector2D::CrossProduct(Outline[Corner] - Outline[0], Outline[Corner + 1] - Outline[0]) >= -0.01);
			}
			Test.TestTrue(Name + TEXT(": wide enough"), Layout.GetContent(Panel).GetSize().X >= 300.f);
			Test.TestFalse(Name + TEXT(": above the hints"), Outline.ContainsByPredicate([&Layout](const FVector2D& Point) { return Point.Y > Layout.Hints.Top + 0.5f; }));
		}
		{
			const TArray<FVector2D>& Outline = Layout.GetPanel(EInventoryPanel::Container);
			Test.TestFalse(TEXT("Take all is inside its panel") + Where, CornersOf(Layout.TakeAll).ContainsByPredicate([&Outline](const FVector2D& Point) { return !IsInside(Outline, Point); }));
			Test.TestFalse(TEXT("and beside its content") + Where, Overlap(Layout.TakeAll, Layout.GetContent(EInventoryPanel::Container)));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryScreenLayoutTest, "TypicalShooter.Inventory.UI.ScreenLayout", InventoryCoreTest::Flags)
bool FInventoryScreenLayoutTest::RunTest(const FString& Parameters)
{
	using namespace InventoryScreenLayoutTest;
	for (const FVector2D& Size : {FVector2D(1920.f, 1080.f), FVector2D(1728.f, 1080.f), FVector2D(2560.f, 1080.f)})
	{
		Check(*this, Size, 5, true);
		Check(*this, Size, 5, false);
	}
	const FInventoryScreenLayout FullHd = FInventoryScreenLayout::Make(FVector2D(1920.f, 1080.f), 5, true);
	TestTrue(TEXT("1080p: the hexes are at least 55 units (R-S2)"), FullHd.HexSize >= 55.f);
	TestTrue(TEXT("The grid takes the height of the screen"), FullHd.Grid.GetSize().Y > 0.9f * 1080.f);
	const FInventoryScreenLayout Alone = FInventoryScreenLayout::Make(FVector2D(1920.f, 1080.f), 5, false);
	TestTrue(TEXT("Without a container the item has the whole left side"),
		Alone.GetContent(EInventoryPanel::Item).GetSize().Y > 2.f * FullHd.GetContent(EInventoryPanel::Item).GetSize().Y);
	const TArray<FVector2D>& Item = FullHd.GetPanel(EInventoryPanel::Item);
	const float Widest = Algo::MaxElementBy(Item, [](const FVector2D& Point) { return Point.X; })->X;
	TestTrue(TEXT("Panels reach into the grid's empty corners"), Widest > FullHd.Grid.Left + 50.f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
