// Tests for the inventory grid in the HUD style (Docs/Features/HudStyle.md R5): cell / highlight colours from the
// palette, the "seal" cell texture, item labels in the style font.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Texture2D.h"
#include "SlateTreeTestUtils.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Slate/InventoryGridItem.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"
#include "UI/Widget/InventoryGridWidget.h"
#include "Widgets/Text/STextBlock.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleGridColorsTest, "TypicalShooter.HudStyle.GridColors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHudStyleGridColorsTest::RunTest(const FString& Parameters)
{
	const FHudGridColors Colors = HudColors::ForGrid();
	TestTrue(TEXT("Cell: frame hue"), Colors.Cell.Equals(HudStyle::Color(EHudColor::Frame).CopyWithNewOpacity(Colors.Cell.A)));
	TestTrue(TEXT("Selected: interactive hue"), Colors.Selected.Equals(HudStyle::Color(EHudColor::Interactive).CopyWithNewOpacity(Colors.Selected.A)));
	TestTrue(TEXT("Drop target: interactive hue"), Colors.DropTarget.Equals(HudStyle::Color(EHudColor::Interactive).CopyWithNewOpacity(Colors.DropTarget.A)));
	TestTrue(TEXT("Drop target stronger than selected"), Colors.DropTarget.A > Colors.Selected.A);
	TestTrue(TEXT("Cursor: player hue"), Colors.Cursor.Equals(HudStyle::Color(EHudColor::Player).CopyWithNewOpacity(Colors.Cursor.A)));
	TestTrue(TEXT("Hovered: text hue"), Colors.Hovered.Equals(HudStyle::Color(EHudColor::Text).CopyWithNewOpacity(Colors.Hovered.A)));

	const SInventoryGrid::FArguments Args;
	TestEqual(TEXT("Slate grid defaults: cell"), Args._CellColor, Colors.Cell);
	TestEqual(TEXT("Slate grid defaults: selected"), Args._SelectedCellColor, Colors.Selected);
	TestEqual(TEXT("Slate grid defaults: drop target"), Args._DropTargetCellColor, Colors.DropTarget);
	TestEqual(TEXT("Slate grid defaults: cursor"), Args._CursorCellColor, Colors.Cursor);

	const UTexture2D* Seal = Cast<UTexture2D>(HudStyle::Get().CellTexture.TryLoad());
	if (TestNotNull(TEXT("Cell texture is set and loads"), Seal))
	{
		TestEqual(TEXT("Cell texture: nearest"), Seal->Filter.GetValue(), TF_Nearest);
		TestEqual(TEXT("Cell brush uses it"), HudStyle::CellBrush().GetResourceObject(), static_cast<UObject*>(const_cast<UTexture2D*>(Seal)));
	}

	UInventoryGridWidget* Grid = NewObject<UInventoryGridWidget>();
	Grid->TakeWidget();
	TestEqual(TEXT("Grid widget draws the seal"), Grid->GetCellBrush().GetResourceObject(), static_cast<UObject*>(const_cast<UTexture2D*>(Seal)));

	const TSharedRef<SInventoryGridItem> Item = SNew(SInventoryGridItem);
	const TSharedPtr<STextBlock> Label = SlateTreeTestUtils::FindFirst<STextBlock>(Item, TEXT("STextBlock"));
	if (TestTrue(TEXT("Item has a label"), Label.IsValid()))
	{
		TestEqual(TEXT("Label: style font"), Label->GetFont().FontObject.Get(), HudStyle::Font(EHudFont::Tiny).FontObject.Get());
		TestEqual(TEXT("Label: tiny size"), Label->GetFont().Size, HudStyle::Font(EHudFont::Tiny).Size);
	}
	return true;
}

#endif
