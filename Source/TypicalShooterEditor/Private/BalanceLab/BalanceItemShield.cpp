#include "BalanceLab/BalanceItemShield.h"

#include "BalanceLab/BalanceItemBuild.h"
#include "BalanceLab/BalanceSetup.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Shield/ShieldTypes.h"

FBalanceItemShield::FBalanceItemShield(const FItemBuildValues& Values)
	: Limit(Values.Get(ItemBuildTags::Item_Property_MaxHeat))
{
	Heat.SetCooling(0.0, Values.Get(ItemBuildTags::Item_Property_Cooling));
}

void FBalanceItemShield::Absorb(const float Time, FShotDamage& InOutDamage)
{
	const float Room = Heat.IsJammed(Time) ? 0.f : FMath::Max(Limit - Heat.GetHeat(Time), 0.f);
	float Left = Room;
	FBlockShieldBehavior().Absorb(InOutDamage, Left);
	if (Left < Room)
	{
		Heat.Add(Time, Left > 0.f ? Room - Left : Limit, Limit);
	}
}

void BalanceItemShield::AddTo(FBalanceSetupStats& Stats, const TConstArrayView<FBalanceSetupItem> Items)
{
	const UInventorySlotLayout* Layout = BalanceItemBuild::GetLayout();
	const FInventorySlot* Slot = Layout ? Layout->Slots.FindByPredicate([](const FInventorySlot& Candidate)
	{
		return Candidate.Role == ItemBuildTags::Item_Role_Shield;
	}) : nullptr;
	if (const TOptional<FBalanceItemBuild> Build = Slot ? BalanceItemBuild::Find(Items, *Slot) : TOptional<FBalanceItemBuild>())
	{
		Stats.ItemShield.Emplace(Build->Values);
		Stats.Bonuses.Add(ECharacterStat::Armor, Build->Values.Get(ItemBuildTags::Item_Property_Armor));
	}
}
