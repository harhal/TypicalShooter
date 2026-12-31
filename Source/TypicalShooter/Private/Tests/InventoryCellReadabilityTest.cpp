// What a cell of the inventory grid shows and how big (InventoryUI R-S3).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "InventoryTestFixture.h"
#include "UI/InventoryCellMetrics.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Slate/InventoryGridItem.h"
#include "UI/Style/HudStyle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryCellReadabilityTest, "TypicalShooter.Inventory.UI.CellReadability", InventoryCoreTest::Flags)
bool FInventoryCellReadabilityTest::RunTest(const FString& Parameters)
{
	const FInventoryCellMetrics Old(50.f);
	const FInventoryCellMetrics Big(100.f);
	TestTrue(TEXT("The icon fills the hexagon in the frame (ItemUpgrades R38b)"), Old.GetIconSize() > 40.f);
	TestEqual(TEXT("The icon scales with the cell"), Big.GetIconSize(), 2.f * Old.GetIconSize());
	TestEqual(TEXT("The label font is the style's at the reference size"), Old.GetLabelFont().Size, HudStyle::Font(EHudFont::Tiny).Size);
	TestEqual(TEXT("and scales with the cell"), Big.GetLabelFont().Size, 2.f * Old.GetLabelFont().Size);
	const float HalfPixels = 2.f * FInventoryCellMetrics(59.f).GetLabelFont().Size / HudStyle::Get().FontGridSize;
	TestTrue(TEXT("in steps of half a font pixel"), FMath::IsNearlyEqual(HalfPixels, FMath::RoundToFloat(HalfPixels), 0.001f));
	TestTrue(TEXT("but stays readable"), FInventoryCellMetrics(10.f).GetLabelFont().Size >= 10.f);

	const FVector2D Size(400.f, 300.f);
	TestTrue(TEXT("The middle cell is in the middle"), Old.GetCellCenter(FHhAxialCoord(0, 0), Size).Equals(Size * 0.5f));
	TestTrue(TEXT("... the others lie around it by the hex size"), Old.GetCellCenter(FHhAxialCoord(1, 0), Size).Equals(
		Size * 0.5f + UHhGridFunctions::HexAxialCoordToPoint(FHhAxialCoord(1, 0), 50.f)));

	const TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid).HexSize(50.f);
	Grid->SetGridRadius(1, 2);
	const FHhAxialCoord Cell(0, 0);
	Grid->AddInventoryItem(nullptr, Cell);
	const TSharedPtr<const SInventoryGridItem> Item = Grid->GetItemViewAt(Cell);
	TestEqual(TEXT("The item view knows the cell size"), Item->GetIconSize(), Old.GetIconSize());
	Grid->SetHexSize(100.f);
	TestEqual(TEXT("and follows it"), Item->GetIconSize(), Big.GetIconSize());

	TestTrue(TEXT("An open cell is filled"), Grid->GetCellFill(FHhAxialCoord(1, 0)).A > 0.f);
	TestEqual(TEXT("A locked one is not"), Grid->GetCellFill(FHhAxialCoord(2, 0)).A, 0.f);
	Grid->SetHoveredCell(FHhAxialCoord(1, 0));
	TestTrue(TEXT("Highlights replace the fill"), Grid->GetCellFill(FHhAxialCoord(1, 0)) == HudColors::ForGrid().Hovered);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
