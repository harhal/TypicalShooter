// Parts of the C++ inventory screen (InventoryUI R-S1, R-S10, R-S11) without a window.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryTestFixture.h"
#include "SlateTreeTestUtils.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Widget/InventoryScreenWidget.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Input/SButton.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryScreenPartsTest, "TypicalShooter.Inventory.UI.ScreenParts", InventoryCoreTest::Flags)
bool FInventoryScreenPartsTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UInventoryScreenWidget> Screen(NewObject<UInventoryScreenWidget>());
	TestEqual(TEXT("Hidden until the inventory opens"), Screen->GetVisibility(), ESlateVisibility::Collapsed);
	Screen->TakeWidget();
	TestNotNull(TEXT("Player grid"), Screen->GetPlayerGrid());
	TestTrue(TEXT("Stats panel"), Screen->GetStatsPanel().IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryButtonsFocusTest, "TypicalShooter.Inventory.UI.KeysAfterButtonClick", InventoryCoreTest::Flags)
bool FInventoryButtonsFocusTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UInventoryScreenWidget> Screen(NewObject<UInventoryScreenWidget>());
	const TSharedRef<SWidget> Slate = Screen->TakeWidget();
	// A focused button makes Slate spend Tab / arrows / Enter on navigation: they never reach the game.
	const TSharedPtr<SButton> TakeAll = SlateTreeTestUtils::FindFirst<SButton>(Slate, TEXT("SButton"));
	if (TestTrue(TEXT("Take all button"), TakeAll.IsValid()))
	{
		TestFalse(TEXT("It does not take the focus"), TakeAll->SupportsKeyboardFocus());
	}
	return true;
}

// The cell of an item being destroyed fills up from the bottom (R-S11).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryDestroyFillTest, "TypicalShooter.Inventory.UI.DestroyFill", InventoryCoreTest::Flags)
bool FInventoryDestroyFillTest::RunTest(const FString& Parameters)
{
	const FVector2D Center(200.f, 100.f);
	auto GetTop = [&Center](const float Fraction)
	{
		double Top = UE_BIG_NUMBER;
		for (const FVector2D& Point : SlatePolygon::MakeHexFill(Center, 50.f, Fraction))
		{
			Top = FMath::Min(Top, Point.Y);
		}
		return Top;
	};
	TestEqual(TEXT("Nothing at the start"), SlatePolygon::MakeHexFill(Center, 50.f, 0.f).Num(), 0);
	TestEqual(TEXT("A quarter of the height"), GetTop(0.25f), 125.0, 0.01);
	TestEqual(TEXT("Half"), GetTop(0.5f), 100.0, 0.01);
	TestEqual(TEXT("Three quarters"), GetTop(0.75f), 75.0, 0.01);
	const TArray<FVector2D> Half = SlatePolygon::MakeHexFill(Center, 50.f, 0.5f);
	TestTrue(TEXT("It starts at the bottom corner"), Half[0].Equals(FVector2D(200.f, 150.f), 0.01));
	TestEqual(TEXT("Half: three corners and the level's two ends"), Half.Num(), 5);
	TestEqual(TEXT("The whole hex at the end"), SlatePolygon::MakeHexFill(Center, 50.f, 1.f).Num(), 6);
	TestEqual(TEXT("up to its top corner"), GetTop(1.f), 50.0, 0.01);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
