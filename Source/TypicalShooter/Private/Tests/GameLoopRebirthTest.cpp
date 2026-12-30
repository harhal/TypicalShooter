// The rebirth slot (ItemUpgrades R25, R25a): its item keeps the character alive after a lethal hit, for the heat of the slot or a soul.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/SlotAbilityComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Tests/GameLoopPlayerFixture.h"
#include "Tests/MovementJumpFixture.h"
#include "Tests/TestItemAbility.h"

namespace GameLoopRebirthTest
{
	using namespace ItemBuildFixture;

	/** Comes back with 40 % of the health; the slot is cold again in 100 s. */
	FItem MakeRebirth()
	{
		FItem Item(TEXT("Rebirth"), { Port(EHexFace::Right, TEXT("Power")) });
		Item.Own(TEXT("RebirthHealth"), 40.f);
		Item.Own(TEXT("MaxHeat"), 100.f);
		Item.Own(TEXT("Cooling"), 1.f);
		Item.Build.Ability = UItemRebirthAbility::StaticClass();
		return Item;
	}

	/** The same for a soul on its right or left; it does not heat. */
	FItem MakeSoulRebirth()
	{
		FItemPort Right;
		Right.Face = EHexFace::Right;
		Right.Resource = ItemTags::Item_Kind_Soul;
		FItemPort Left = Right;
		Left.Face = EHexFace::Left;
		FItem Item(TEXT("Rebirth"), { Right, Left });
		Item.Own(TEXT("RebirthHealth"), 40.f);
		Item.Build.Ability = UTestSoulRebirthAbility::StaticClass();
		return Item;
	}

	FInventoryItemManifest MakeSoul()
	{
		FTags_ItemFragment Tags;
		Tags.Tags.AddTag(ItemTags::Item_Kind_Soul);
		FInventoryItemManifest Soul;
		Soul.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FTags_ItemFragment>(Tags));
		return Soul;
	}

	/** A mortal player (MaxHealth 50) with an inventory whose only slot is the rebirth one in the centre. */
	struct FReborn : GameLoopPlayerFixture::FPlayer
	{
		UInventoryComponent* Inventory = nullptr;
		USlotHeatComponent* Heat = nullptr;
		TSharedRef<int32> Depleted = MakeShared<int32>(0);

		explicit FReborn(const ShootingTest::FWorldFixture& F) : FPlayer(GameLoopPlayerFixture::Spawn(F))
		{
			AActor* Actor = Asc->GetOwner();
			Inventory = MovementJumpTest::AddInventory(*Actor, TEXT("Rebirth"));
			Heat = NewObject<USlotHeatComponent>(Actor);
			Heat->RegisterComponent();
			USlotAbilityComponent* Abilities = NewObject<USlotAbilityComponent>(Actor);
			Abilities->RegisterComponent();
			Abilities->AddBasicAbility(ItemBuildTags::Item_Role_Rebirth, nullptr, INDEX_NONE);
			Health->GetDepletedDelegate().AddLambda([Counter = Depleted] { ++*Counter; });
			Life->SetMortal(true);
		}

		/** Of the item in the slot, which must be there. */
		const UItemRebirthAbility* GetAbility() const { return CastChecked<UItemRebirthAbility>(Asc->GetActivatableAbilities()[0].GetPrimaryInstance()); }

		UInventoryItem* Put(const FItem& Item, const int32 Q = 0) const { return Inventory->AddItem(Manifest(Item), FHhAxialCoord(Q, 0)); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthLethalTest, "TypicalShooter.GameLoop.Rebirth.SurvivesALethalHit", ItemBuildFixture::Flags)
bool FGameLoopRebirthLethalTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	P.Put(MakeRebirth());
	P.Hit(10.f);
	TestEqual(TEXT("A hit that does not kill is a usual one"), P.Value(), 40.f);
	P.Hit(500.f);
	TestFalse(TEXT("A lethal hit does not kill"), P.Life->IsDead());
	TestEqual(TEXT("The item's share of the health"), P.Value(), 20.f);
	TestEqual(TEXT("Nobody hears of a death"), *P.Depleted, 0);
	F.Tick(0.1f);
	TestEqual(TEXT("... and it stays so"), P.Value(), 20.f);
	P.Hit(500.f);
	TestTrue(TEXT("The second lethal hit kills"), P.Life->IsDead());
	TestEqual(TEXT("... once"), *P.Died, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthColdTest, "TypicalShooter.GameLoop.Rebirth.WaitsForAColdSlot", ItemBuildFixture::Flags)
bool FGameLoopRebirthColdTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	P.Put(MakeRebirth());
	TestTrue(TEXT("Ready from the start"), P.GetAbility()->IsReady());
	P.Hit(500.f);
	TestTrue(TEXT("A rebirth heats the slot up to the limit"), P.Heat->IsJammed(0) && P.Heat->GetHeat(0) == 100.f);
	F.World->TimeSeconds += 90.f;
	TestFalse(TEXT("Not ready while the slot is warm"), P.GetAbility()->IsReady());
	F.World->TimeSeconds += 11.f;
	TestTrue(TEXT("Ready in the cold slot"), P.GetAbility()->IsReady());
	P.Hit(500.f);
	TestFalse(TEXT("... and it saves again"), P.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthSoulTest, "TypicalShooter.GameLoop.Rebirth.CostsASoul", ItemBuildFixture::Flags)
bool FGameLoopRebirthSoulTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	P.Put(MakeSoulRebirth());
	TestFalse(TEXT("Not ready without a soul"), P.GetAbility()->IsReady());
	P.Inventory->AddItem(MakeSoul(), FHhAxialCoord(1, 0));
	P.Inventory->AddItem(MakeSoul(), FHhAxialCoord(-1, 0));
	TestTrue(TEXT("Ready with one"), P.GetAbility()->IsReady());
	P.Hit(10.f);
	TestEqual(TEXT("A usual hit takes no soul"), P.Inventory->GetNumItems(), 3);
	P.Hit(500.f);
	TestEqual(TEXT("A lethal one leaves the share of the health"), P.Value(), 20.f);
	TestEqual(TEXT("... for a soul"), P.Inventory->GetNumItems(), 2);
	TestEqual(TEXT("... and no heat"), P.Heat->GetHeat(0), 0.f);
	P.Hit(500.f);
	TestFalse(TEXT("The second soul works at once"), P.Life->IsDead());
	P.Hit(500.f);
	TestTrue(TEXT("Without souls it is a usual death"), P.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthSwapTest, "TypicalShooter.GameLoop.Rebirth.AnotherItemDoesNotRenewIt", ItemBuildFixture::Flags)
bool FGameLoopRebirthSwapTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	UInventoryItem* First = P.Put(MakeRebirth());
	P.Hit(500.f);
	P.Inventory->DestroyItem(First);
	P.Put(MakeRebirth());
	P.Hit(500.f);
	TestTrue(TEXT("The slot is spent, not the item"), P.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthEmptyTest, "TypicalShooter.GameLoop.Rebirth.NothingWithoutTheItem", ItemBuildFixture::Flags)
bool FGameLoopRebirthEmptyTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn Empty(F);
	Empty.Hit(500.f);
	TestTrue(TEXT("An empty slot: a usual death"), Empty.Life->IsDead());

	const FReborn Wrong(F);
	FItem Shield(TEXT("Shield"), {});
	Shield.Own(TEXT("RebirthHealth"), 40.f);
	Wrong.Put(Shield);
	Wrong.Hit(500.f);
	TestTrue(TEXT("An item of another kind does not work there"), Wrong.Life->IsDead());

	const FReborn Leaves(F);
	Leaves.Put(MakeRebirth());
	Leaves.Life->Die();
	TestTrue(TEXT("Clocking out is final"), Leaves.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthUpgradeTest, "TypicalShooter.GameLoop.Rebirth.UpgradesWork", ItemBuildFixture::Flags)
bool FGameLoopRebirthUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	FItem Upgrade(TEXT("Power"), {});
	Upgrade.Give(TEXT("RebirthHealth"), 20.f);
	P.Put(MakeRebirth());
	P.Put(Upgrade, 1);
	P.Hit(500.f);
	TestEqual(TEXT("An upgrade adds to the share"), P.Value(), 30.f);
	return true;
}

#endif
