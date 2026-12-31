// The look of the inventory cells (ItemUpgrades R38, R38a, R38b): pictures, places of the icons, what the grid's widgets are given.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameplayTagsManager.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Items/ItemTags.h"
#include "UI/ItemGrid/ItemCellArt.h"
#include "UI/ItemGrid/ItemCellPainter.h"
#include "UI/ItemGrid/ItemPlacesLayer.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Slate/InventoryGridItem.h"
#include "UObject/StrongObjectPtr.h"

namespace ItemCellLookTest
{
	using namespace ItemBuildFixture;

	FItem MakeGun()
	{
		return FItem(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Ammo")) });
	}

	struct FGridFixture : FBuildsFixture
	{
		TStrongObjectPtr<UItemsContainer_Presenter> Presenter;
		TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid);

		FGridFixture() : FBuildsFixture(MakeGun())
		{
			Presenter.Reset(UItemsContainer_Presenter::CreatePresenter(Inventory));
			Presenter->SetView(Grid);
		}
		~FGridFixture() { Presenter->SetView(nullptr); }

		TOptional<FItemCellDisplay> CellAt(const int32 Q, const int32 R) const
		{
			const TSharedPtr<const SInventoryGridItem> View = Grid->GetItemViewAt(FHhAxialCoord(Q, R));
			return View ? View->GetCell() : TOptional<FItemCellDisplay>();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemCellPicturesTest, "TypicalShooter.Inventory.UI.Cell.EverythingHasAPicture", ItemBuildFixture::Flags)
bool FItemCellPicturesTest::RunTest(const FString& Parameters)
{
	const TSharedRef<const FItemCellArt> Art = FItemCellArt::Get();
	TestNotNull(TEXT("The frame"), Art->Frame.GetResourceObject());
	TestNotNull(TEXT("The hexagon"), Art->Plate.GetResourceObject());
	FGameplayTagContainer Shown = UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemBuildTags::Item_Role);
	Shown.AppendTags(UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemTags::Item_Kind));
	TSet<const UObject*> Pictures;
	for (const FGameplayTag& Tag : Shown)
	{
		const FItemCellArt::FTagArt* Look = Art->Find(Tag);
		const UObject* Picture = Look ? Look->Icon.GetResourceObject() : nullptr;
		TestTrue(Tag.ToString() + TEXT(" has an icon of its own"), Picture && !Pictures.Contains(Picture));
		Pictures.Add(Picture);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemCellGeometryTest, "TypicalShooter.Inventory.UI.Cell.IconsStandAtTheirFaces", ItemBuildFixture::Flags)
bool FItemCellGeometryTest::RunTest(const FString& Parameters)
{
	constexpr float HexSize = 100.f;
	const FVector2D Center(30.0, 40.0);
	for (int32 Index = 0; Index < HexFaces::Num; ++Index)
	{
		const EHexFace Face = HexFaces::FromIndex(Index);
		const FVector2D Neighbor = UHhGridFunctions::HexAxialCoordToPoint(HexFaces::GetNeighborOffset(Face), HexSize);
		const FVector2D Offset = ItemCellGeometry::GetPortCenter(Center, HexSize, Face) - Center;
		TestTrue(TEXT("The icon stands on the way to the neighbour"), Offset.GetSafeNormal().Equals(Neighbor.GetSafeNormal(), 0.01));
		TestTrue(TEXT("... inside the item's own cell"), Offset.Size() < Neighbor.Size() * 0.5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemCellViewsTest, "TypicalShooter.Inventory.UI.Cell.ViewsFollowTheBuilds", ItemBuildFixture::Flags)
bool FItemCellViewsTest::RunTest(const FString& Parameters)
{
	using namespace ItemCellLookTest;
	const FGridFixture F;
	const SItemPlacesLayer& Places = F.Grid->GetPlacesLayer();
	TestTrue(TEXT("The shield slot is empty: its role is drawn"), Places.GetMarks(FHhAxialCoord(3, 0)) == TArray<FGameplayTag>{ Role(TEXT("Shield")) });
	TestTrue(TEXT("The built-in gun lies in the middle"), Places.GetMarks(FHhAxialCoord(0, 0)).IsEmpty());
	TestTrue(TEXT("... with a place at its port"), Places.GetMarks(FHhAxialCoord(1, 0)) == TArray<FGameplayTag>{ Role(TEXT("Ammo")) });

	UInventoryItem* Gun = F.Put(MakeGun(), 0, 0);
	const FItem Shells(TEXT("Ammo"), {});
	F.Put(Shells, 1, 0);
	TestTrue(TEXT("The gun's view has its port, connected"), F.CellAt(0, 0) && F.CellAt(0, 0)->Ports.Num() == 1 && F.CellAt(0, 0)->Ports[0].bConnected);
	TestTrue(TEXT("The shells work"), F.CellAt(1, 0) && !F.CellAt(1, 0)->bIdle);
	TestEqual(TEXT("... and are bright"), F.Grid->GetItemViewAt(FHhAxialCoord(1, 0))->GetRenderOpacity(), 1.f);

	F.Inventory->RotateItem(Gun);
	TestTrue(TEXT("The port turned away"), F.CellAt(0, 0) && F.CellAt(0, 0)->Ports[0] == FItemPortDisplay{ EHexFace::BottomRight, Role(TEXT("Ammo")), false });
	TestTrue(TEXT("The shells do nothing now"), F.CellAt(1, 0) && F.CellAt(1, 0)->bIdle);
	TestTrue(TEXT("... and are dimmed"), F.Grid->GetItemViewAt(FHhAxialCoord(1, 0))->GetRenderOpacity() < 1.f);
	TestTrue(TEXT("The place moved with the port"), Places.GetMarks(FHhAxialCoord(0, 1)) == TArray<FGameplayTag>{ Role(TEXT("Ammo")) });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemCellContainerTest, "TypicalShooter.Inventory.UI.Cell.ContainersShowPorts", ItemBuildFixture::Flags)
bool FItemCellContainerTest::RunTest(const FString& Parameters)
{
	using namespace ItemCellLookTest;
	const InventoryCoreTest::FFixture Box;
	const TStrongObjectPtr<UItemsContainer_Presenter> Presenter(UItemsContainer_Presenter::CreatePresenter(Box.Inventory));
	const TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid);
	Presenter->SetView(Grid);
	UInventoryItem* Gun = Box.Inventory->AddItem(Manifest(MakeGun()), FHhAxialCoord(0, 0));
	auto Face = [&Grid]()
	{
		const TOptional<FItemCellDisplay> Cell = Grid->GetItemViewAt(FHhAxialCoord(0, 0))->GetCell();
		return Cell && Cell->Ports.Num() == 1 && !Cell->bIdle ? Cell->Ports[0].Face : EHexFace::Count;
	};
	TestTrue(TEXT("An item in a container shows its port and is not dimmed"), Face() == EHexFace::Right);
	Box.Inventory->RotateItem(Gun);
	TestTrue(TEXT("... which turns with it"), Face() == EHexFace::BottomRight);
	Presenter->SetView(nullptr);
	return true;
}

#endif
