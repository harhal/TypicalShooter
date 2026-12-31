// The arrows of the ports (ItemUpgrades R38c) and the cells lit up for a carried item (R38).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UI/ItemGrid/ItemPortArrows.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/InventoryGrid.h"
#include "UObject/StrongObjectPtr.h"

namespace ItemArrowTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun()
	{
		return FItem(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")) });
	}

	struct FArrows : FBuildsFixture
	{
		FItemPortArrows Arrows;

		FArrows() : FBuildsFixture(MakeGun()) {}

		void Refresh() { Arrows.SetDisplay(ItemGridDisplay::Build(Inventory->GetPlacedItems(), Builds)); }
		float Extension() const { return Arrows.Get().IsEmpty() ? -1.f : Arrows.Get()[0].Extension; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemArrowSlidesTest, "TypicalShooter.Inventory.UI.Arrow.SlidesOutAndBack", ItemBuildFixture::Flags)
bool FItemArrowSlidesTest::RunTest(const FString& Parameters)
{
	using namespace ItemArrowTest;
	FArrows F;
	UInventoryItem* Gun = F.Put(MakeGun(), 0, 0);
	F.Refresh();
	TestEqual(TEXT("The arrow is there before anything is connected, folded"), F.Extension(), 0.f);
	TestFalse(TEXT("... and rests"), F.Arrows.IsMoving());

	const FItem Shells(TEXT("Ammo"), {});
	UInventoryItem* ShellsItem = F.Put(Shells, 1, 0);
	F.Refresh();
	TestEqual(TEXT("Connected: it starts folded"), F.Extension(), 0.f);
	TestTrue(TEXT("... on its way for half the time"), F.Arrows.Advance(0.5f, 1.f));
	TestEqual(TEXT("... it is half out"), F.Extension(), 0.5f);
	F.Refresh();
	TestEqual(TEXT("Another change does not start it again"), F.Extension(), 0.5f);
	TestFalse(TEXT("... then arrives"), F.Arrows.Advance(1.f, 1.f));
	TestEqual(TEXT("... out"), F.Extension(), 1.f);

	F.Inventory->RemoveItem(ShellsItem);
	F.Refresh();
	TestTrue(TEXT("Disconnected: it goes back"), F.Extension() == 1.f && F.Arrows.Advance(0.5f, 1.f) && F.Extension() == 0.5f);

	F.Inventory->RotateItem(Gun);
	F.Refresh();
	TestTrue(TEXT("At another face it is folded at once"), F.Extension() == 0.f && F.Arrows.Get()[0].Face == EHexFace::BottomRight);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemArrowFirstShownTest, "TypicalShooter.Inventory.UI.Arrow.ShownAsItIsAtFirst", ItemBuildFixture::Flags)
bool FItemArrowFirstShownTest::RunTest(const FString& Parameters)
{
	using namespace ItemArrowTest;
	FArrows F;
	const FItem Shells(TEXT("Ammo"), {});
	F.Put(MakeGun(), 0, 0);
	F.Put(Shells, 1, 0);
	F.Refresh();
	TestTrue(TEXT("An opened inventory shows its links without movement"), F.Extension() == 1.f && !F.Arrows.IsMoving());

	FItemPort Soul;
	Soul.Resource = FGameplayTag::RequestGameplayTag(TEXT("Item.Kind.Soul"));
	const FItem Altar(TEXT("Shield"), { Soul });
	F.Put(Altar, 3, 0);
	F.Refresh();
	TestEqual(TEXT("A port that holds items for an ability has no arrow"), F.Arrows.Get().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemFitsLitTest, "TypicalShooter.Inventory.UI.Cell.CarriedItemLightsItsCells", ItemBuildFixture::Flags)
bool FItemFitsLitTest::RunTest(const FString& Parameters)
{
	using namespace ItemArrowTest;
	const FBuildsFixture F(MakeGun());
	const TStrongObjectPtr<UItemsContainer_Presenter> Presenter(UItemsContainer_Presenter::CreatePresenter(F.Inventory));
	const TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid);
	Presenter->SetView(Grid);
	const FItem Shells(TEXT("Ammo"), {});
	UInventoryItem* ShellsItem = F.Put(Shells, 0, 3);
	const FHhAxialCoord AtPort(1, 0);
	TestTrue(TEXT("Nothing is lit without a carried item"), Grid->GetCellHighlight(AtPort) == EInventoryCellHighlight::None);
	Grid->SetCarriedItem(ShellsItem);
	TestTrue(TEXT("The place at the port is lit"), Grid->GetCellHighlight(AtPort) == EInventoryCellHighlight::Fits);
	TestTrue(TEXT("... a cell without a port is not"), Grid->GetCellHighlight(FHhAxialCoord(-1, 0)) == EInventoryCellHighlight::None);
	Grid->SetHoveredCell(AtPort);
	TestTrue(TEXT("The cell under the mouse still differs"), Grid->GetCellHighlight(AtPort) == EInventoryCellHighlight::Hovered);
	Grid->SetHoveredCell({});
	Grid->SetCarriedItem(nullptr);
	TestTrue(TEXT("Put down: nothing is lit"), Grid->GetCellHighlight(AtPort) == EInventoryCellHighlight::None);
	Presenter->SetView(nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemDragToldTest, "TypicalShooter.Inventory.UI.DragIsToldFromStartToEnd", ItemBuildFixture::Flags)
bool FItemDragToldTest::RunTest(const FString& Parameters)
{
	using namespace ItemArrowTest;
	const FBuildsFixture F(MakeGun());
	const TStrongObjectPtr<UItemsContainer_Presenter> Presenter(UItemsContainer_Presenter::CreatePresenter(F.Inventory));
	const TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid);
	Presenter->SetView(Grid);
	const UInventoryItem* Gun = F.Put(MakeGun(), 0, 0);
	TArray<const UInventoryItem*> Told;
	Presenter->OnItemDragged.AddLambda([&Told](const UInventoryItem* Item) { Told.Add(Item); });
	const TSharedRef<FInventoryItemDragDropOp> Op = FInventoryItemDragDropOp::New(*Grid->MakeDragPayload(FHhAxialCoord(0, 0)), FSlateBrush(), FVector2D::UnitVector);
	TestTrue(TEXT("The dragged item is told"), Told == TArray<const UInventoryItem*>{ Gun });
	Op->OnDrop(false, FPointerEvent());
	TestTrue(TEXT("... and that it is let go, even over nothing"), Told == TArray<const UInventoryItem*>{ Gun, nullptr });
	Presenter->SetView(nullptr);
	return true;
}

#endif
