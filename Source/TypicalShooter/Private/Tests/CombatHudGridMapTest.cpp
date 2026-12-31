// The map of the inventory grid in the combat HUD in MVP (IchorAndBomb R25, R27): UGridMapStatusComponent is the model, UGridMap_Presenter
// pushes it into an IGridMap_View, SGridMap draws it and cools the slots by itself between pushes.

#include "Tests/ShieldItemFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "HhGridFunctions.h"
#include "ItemBuild/CellOutage.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "Items/ItemTags.h"
#include "NeoPlasma/NeoPlasmaTags.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/GridMapStatusComponent.h"
#include "UI/CombatHud/GridMap_Presenter.h"
#include "UI/Slate/GridMap.h"
#include "UObject/StrongObjectPtr.h"

namespace CombatHudGridMapTest
{
	using namespace ItemBuildFixture;

	struct FFakeView : IGridMap_View
	{
		FGridMap Shown;
		int32 Pushes = 0;
		virtual void SetMap(const FGridMap& Map) override
		{
			Shown = Map;
			++Pushes;
		}

		const FGridMapCell& At(const int32 Q, const int32 R) const
		{
			static const FGridMapCell None;
			const FGridMapCell* Found = Shown.Cells.FindByPredicate([Q, R](const FGridMapCell& Cell) { return Cell.Location == FHhAxialCoord(Q, R); });
			return Found ? *Found : None;
		}
	};

	/** The slots of FBuildsFixture with their heat, the map pushed into a view. */
	struct FMapFixture : FShieldFixture
	{
		const TSharedRef<FFakeView> View = MakeShared<FFakeView>();
		const TStrongObjectPtr<UGridMap_Presenter> Presenter{ NewObject<UGridMap_Presenter>() };
		UGridMapStatusComponent* Model = nullptr;

		FMapFixture()
		{
			Model = NewObject<UGridMapStatusComponent>(Actor, TEXT("Map"));
			Model->RegisterComponent();
			Presenter->SetView(View);
			Presenter->SetModel(Model);
		}

		template <class TFragment>
		void PutOne(const TFragment& Fragment, const int32 Q, const int32 R) const
		{
			FInventoryItemManifest Made;
			Made.Fragments.Add(TInstancedStruct<FItemFragment>::Make<TFragment>(Fragment));
			Inventory->AddItem(Made, FHhAxialCoord(Q, R));
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMapCellsTest, "TypicalShooter.CombatHud.GridMap.CellsAndItems", ItemBuildFixture::Flags)
bool FGridMapCellsTest::RunTest(const FString& Parameters)
{
	using namespace CombatHudGridMapTest;
	const FMapFixture F;
	const UItemBuildSettings& Looks = *GetDefault<UItemBuildSettings>();
	TestEqual(TEXT("Every cell of the grid"), F.View->Shown.Cells.Num(), UHhGridFunctions::GetHexSpiralLength(F.Inventory->GetGridRadius()));
	TestTrue(TEXT("An open cell is empty"), F.View->At(1, 0).bOpen && !F.View->At(1, 0).Item);
	TestEqual(TEXT("The open slots"), F.View->Shown.Slots.Num(), F.Inventory->GetSlotLayout()->Slots.Num());
	TestEqual(TEXT("... in the colour of the role"), F.View->Shown.Slots[F.WeaponSlot].Color, Looks.FindLook(Role(TEXT("Weapon")))->Color);

	FTags_ItemFragment Soul;
	Soul.Tags.AddTag(ItemTags::Item_Kind_Junk);
	Soul.Tags.AddTag(ItemTags::Item_Kind_Soul);
	F.PutOne(Soul, 1, 0);
	F.Put(FItem(TEXT("Ammo"), {}), 0, 1);
	TestTrue(TEXT("A soul is a soul, not just junk"), F.View->At(1, 0).Item == Looks.FindLook(ItemTags::Item_Kind_Soul)->Color);
	TestTrue(TEXT("An upgrade by its role"), F.View->At(0, 1).Item == Looks.FindLook(Role(TEXT("Ammo")))->Color);

	F.Inventory->SetSlots(F.Inventory->GetSlotLayout(), { F.WeaponSlot });
	TestEqual(TEXT("A closed slot is not shown"), F.View->Shown.Slots.Num(), 1);
	TestFalse(TEXT("... its cell is closed"), F.View->At(3, 0).bOpen);

	F.Presenter->SetModel(nullptr);
	TestTrue(TEXT("Nobody, no map"), F.View->Shown.Cells.IsEmpty());
	const int32 Pushes = F.View->Pushes;
	F.Inventory->SetDisabledCells({ FHhAxialCoord(0, 0) });
	TestEqual(TEXT("The old model is no longer followed"), F.View->Pushes, Pushes);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMapOutageTest, "TypicalShooter.CombatHud.GridMap.DisabledAndProtected", ItemBuildFixture::Flags)
bool FGridMapOutageTest::RunTest(const FString& Parameters)
{
	using namespace CombatHudGridMapTest;
	const FMapFixture F;
	F.Asc->AddLooseGameplayTag(NeoPlasmaTags::State_Plasmed);
	F.Inventory->SetDisabledCells({ FHhAxialCoord(0, 0), FHhAxialCoord(-1, 0) });
	TestTrue(TEXT("Plasmed"), F.View->Shown.bPlasmed);
	TestTrue(TEXT("The spot"), F.View->At(0, 0).bDisabled && F.View->At(-1, 0).bDisabled && !F.View->At(1, 0).bDisabled);

	FFuse_ItemFragment Fuse;
	Fuse.Radius = 1;
	F.PutOne(Fuse, 1, 0);
	TestTrue(TEXT("The fuse takes its part back"), !F.View->At(0, 0).bDisabled && F.View->At(0, 0).bProtected && F.View->At(1, 0).bProtected);
	TestTrue(TEXT("... the rest stays"), F.View->At(-1, 0).bDisabled && !F.View->At(-1, 0).bProtected);

	F.Inventory->SetDisabledCells({});
	F.Asc->RemoveLooseGameplayTag(NeoPlasmaTags::State_Plasmed);
	TestTrue(TEXT("Over"), !F.View->Shown.bPlasmed && !F.View->At(-1, 0).bDisabled);
	TestTrue(TEXT("The protected cells are seen before it happens too"), F.View->At(0, 0).bProtected);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGridMapHeatTest, "TypicalShooter.CombatHud.GridMap.HeatOfTheSlots", ItemBuildFixture::Flags)
bool FGridMapHeatTest::RunTest(const FString& Parameters)
{
	using namespace CombatHudGridMapTest;
	const FMapFixture F;
	FItem Gun(TEXT("Weapon"), {});
	Gun.Own(TEXT("MaxHeat"), 100.f);
	Gun.Own(TEXT("Cooling"), 10.f);
	F.Put(Gun, 0, 0);
	F.Heat->AddHeat(F.WeaponSlot, 100.f);
	const FGridMapSlot& Pushed = F.View->Shown.Slots[F.WeaponSlot];
	TestTrue(TEXT("The heat is pushed"), Pushed.Heat.bHeats && Pushed.Heat.Fraction == 1.f && Pushed.Heat.bJammed);

	double Now = 5.0;
	const TSharedRef<SGridMap> Map = SNew(SGridMap).Clock([&Now] { return Now; });
	TestEqual(TEXT("Without a grid it takes no room"), Map->ComputeDesiredSize(1.f), FVector2D::ZeroVector);
	Map->SetMap(F.View->Shown);
	TestTrue(TEXT("With one it does"), Map->ComputeDesiredSize(1.f).GetMin() > UCombatHudSettings::Get().MapHexSize * F.Inventory->GetGridRadius());
	const FGridMapSlot& Slot = Map->GetMap().Slots[F.WeaponSlot];
	Now += 5.0;
	TestEqual(TEXT("Between the pushes it cools by itself"), Map->GetHeatFraction(Slot), 0.5f, 0.001f);
	TestTrue(TEXT("... still jammed"), Map->IsJammed(Slot));
	Now += 6.0;
	TestTrue(TEXT("Cold, it works"), Map->GetHeatFraction(Slot) == 0.f && !Map->IsJammed(Slot));

	FGridMapCell Cell;
	const FLinearColor Closed = Map->GetCellColor(Cell);
	Cell.bOpen = true;
	const FLinearColor Empty = Map->GetCellColor(Cell);
	Cell.Item = FLinearColor::Red;
	TestTrue(TEXT("Closed, empty and taken cells differ"), Closed != Empty && Empty != Map->GetCellColor(Cell) && Map->GetCellColor(Cell) == FLinearColor::Red);
	return true;
}

#endif
