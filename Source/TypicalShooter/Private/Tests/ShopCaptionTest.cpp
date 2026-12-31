// Tests for the caption over a container's grid (LevelStructures D2, D3): a shop offer shows its goods, the price with
// how much of it lies inside and how to trade; a plain container shows none. Bare world, presenter + Slate grid.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "InventoryComponent.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "ItemsContainer.h"
#include "Items/GameItemSettings.h"
#include "Shop/JunkItems.h"
#include "Shop/JunkPrice.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/ContainerCaption.h"
#include "UI/Slate/InventoryGrid.h"
#include "UObject/StrongObjectPtr.h"

namespace ShopCaptionTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Presenter + Slate grid bound to one container. */
	struct FBoundGrid
	{
		TStrongObjectPtr<UItemsContainer_Presenter> Presenter;
		TSharedRef<SInventoryGrid> Grid = SNew(SInventoryGrid);

		explicit FBoundGrid(const TScriptInterface<IItemsContainer_Model>& Model)
			: Presenter(UItemsContainer_Presenter::CreatePresenter(Model))
		{
			Presenter->SetView(Grid);
		}

		~FBoundGrid()
		{
			Presenter->SetView(nullptr);
		}
	};

	ALevelShopOffer* SpawnOffer(UWorld& World, const TArray<FJunkAmount>& Price)
	{
		const FTransform Transform(FVector::ZeroVector);
		ALevelShopOffer* Offer = World.SpawnActorDeferred<ALevelShopOffer>(TileTestContent::GetSlotPrefab(ELevelSlotKind::ShopOffer), Transform);
		Offer->SetOffer(GameItems::MakeSoul(), Price);
		Offer->FinishSpawning(Transform);
		return Offer;
	}

	void Put(const AItemsContainer& Container, const FInventoryItemManifest& Manifest)
	{
		UInventoryComponent& Inventory = *Container.InventoryComponent;
		if (const TOptional<FHhAxialCoord> Free = Inventory.FindFreeLocation())
		{
			Inventory.AddItem(Manifest, *Free);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopCaptionTest, "TypicalShooter.Shop.Caption", ShopCaptionTest::Flags)
bool FShopCaptionTest::RunTest(const FString& Parameters)
{
	using namespace ShopCaptionTest;
	ShootingTest::FWorldFixture Fixture(true);
	const TArray<FJunkAmount> Price{{ItemTags::Item_Kind_Chrome, 2}, {ItemTags::Item_Kind_Sulfur, 1}};
	TestEqual(TEXT("Progress per kind"), JunkPrice::DescribeProgress(Price, {}).ToString(), FString(TEXT("Chrome 0/2 + Sulfur 0/1")));

	ALevelShopOffer* Offer = SpawnOffer(*Fixture.World, Price);
	const FBoundGrid Bound(Offer);
	const FItemsContainerCaption& Caption = Bound.Grid->GetCaption();
	TestTrue(TEXT("The title is the goods"), Caption.Title.ToString().Contains(TEXT("Soul")));
	TestTrue(TEXT("The detail shows the price"), Caption.Detail.ToString().Contains(TEXT("Chrome 0/2 + Sulfur 0/1")));
	TestFalse(TEXT("A hint says how to trade"), Caption.Hint.IsEmpty());

	Put(*Offer, GameItems::MakeJunk(ItemTags::Item_Kind_Chrome));
	TestTrue(TEXT("The detail follows the junk put inside"), Bound.Grid->GetCaption().Detail.ToString().Contains(TEXT("Chrome 1/2 + Sulfur 0/1")));
	Put(*Offer, GameItems::MakeJunk(ItemTags::Item_Kind_Chrome));
	Put(*Offer, GameItems::MakeJunk(ItemTags::Item_Kind_Sulfur));
	TestTrue(TEXT("Sold"), Offer->IsSold());
	TestTrue(TEXT("The detail says sold"), Bound.Grid->GetCaption().Detail.ToString().Contains(TEXT("Sold")));
	TestTrue(TEXT("The title stays the goods"), Bound.Grid->GetCaption().Title.ToString().Contains(TEXT("Soul")));

	AItemsContainer* Plain = Fixture.World->SpawnActor<AItemsContainer>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
	const FBoundGrid PlainBound(Plain);
	TestTrue(TEXT("A plain container has no caption"), PlainBound.Grid->GetCaption().IsEmpty());

	const TSharedRef<SContainerCaption> View = SNew(SContainerCaption);
	TestEqual(TEXT("An empty caption is collapsed"), View->GetVisibility(), EVisibility::Collapsed);
	View->SetCaption(Caption);
	TestTrue(TEXT("A caption is shown"), View->GetVisibility().IsVisible());
	View->SetCaption(FItemsContainerCaption());
	TestEqual(TEXT("Cleared again"), View->GetVisibility(), EVisibility::Collapsed);
	return true;
}

#endif
