// The rebirth items of the game in Play In Editor (ItemUpgrades R25, R25a): the real character survives a lethal hit with each.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/HitResult.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Tests/WeaponExampleFlow.h"

namespace GameLoopRebirthFlowTest
{
	int32 FindSlot(const WeaponExampleFlow::FState& State)
	{
		return State.Inventory->GetOwner()->FindComponentByClass<UItemBuildComponent>()->FindSlot(ItemBuildTags::Item_Role_Rebirth);
	}

	/** Share of the health the player has right after a hit far over it; 0 = it ran out, the immortal player of the sandbox is refilled a tick later. */
	float HitToDeath(const WeaponExampleFlow::FState& State)
	{
		const AActor* Player = State.Inventory->GetOwner();
		const UHealthComponent* Health = Player->FindComponentByClass<UHealthComponent>();
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Health->GetMaxHealth() * 100.f);
		Player->FindComponentByClass<UGasDamageReceiverComponent>()->ReceiveShotDamage(Damage, FHitResult());
		return Health->GetHealth() / Health->GetMaxHealth();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthFlowTest, "TypicalShooter.GameLoop.Rebirth.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGameLoopRebirthFlowTest::RunTest(const FString& Parameters)
{
	using namespace WeaponExampleFlow;
	using namespace GameLoopRebirthFlowTest;
	const UItemDefinition* Contract = ItemExampleContent::Load(TEXT("SoulContract"));
	const FItemBuild_ItemFragment* Build = Contract ? Contract->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	const FItemPort* Port = Build ? Build->Ports.FindByPredicate([](const FItemPort& Each) { return Each.Resource.IsValid(); }) : nullptr;
	if (!TestNotNull(TEXT("The soul contract takes a resource"), Port))
	{
		return false;
	}
	const EHexFace Face = Port->Face;
	const TSharedRef<FState> State = MakeShared<FState>();
	Start(*this, State);
	Step(State, [this, State, Face]()
	{
		const int32 Slot = FindSlot(*State);
		State->Inventory->OpenArea(Slot);
		const FHhAxialCoord Cell = State->Inventory->GetSlotLayout()->Slots[Slot].Location;
		State->Put(TEXT("SoulContract"), Cell);
		State->Cell = State->Put(TEXT("Soul"), HexFaces::GetNeighbor(Cell, Face));
		TestTrue(TEXT("The soul lies at the contract"), State->Cell.IsValid());
		TestTrue(TEXT("The contract saves"), HitToDeath(*State) > 0.f);
		TestFalse(TEXT("... for the soul"), State->Inventory->GetItemLocation(State->Cell.Get()).IsSet());
		TestEqual(TEXT("Without a soul it does not"), HitToDeath(*State), 0.f);
	}, 0.3f);
	Step(State, [this, State]()
	{
		const int32 Slot = FindSlot(*State);
		State->Put(TEXT("SecondLife"), State->Inventory->GetSlotLayout()->Slots[Slot].Location);
		TestTrue(TEXT("The second life saves"), HitToDeath(*State) > 0.f);
		TestTrue(TEXT("... for the heat of the slot"), State->Inventory->GetOwner()->FindComponentByClass<USlotHeatComponent>()->IsJammed(Slot));
		TestEqual(TEXT("... once till it is cold"), HitToDeath(*State), 0.f);
	}, 0.3f);
	Finish();
	return true;
}

#endif
