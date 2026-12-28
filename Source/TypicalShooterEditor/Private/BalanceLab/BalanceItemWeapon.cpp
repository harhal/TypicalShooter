#include "BalanceLab/BalanceItemWeapon.h"

#include "BalanceLab/BalanceWeaponClock.h"
#include "ItemAbilities/ItemAttackAbility.h"
#include "ItemAbilities/ItemAttackStats.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/ItemUpgradeTree.h"
#include "Items/ItemDefinition.h"
#include "Weapons/WeaponHeat.h"

namespace BalanceItemWeaponPrivate
{
	/** Shots until the heat reaches Limit, the trigger kept pressed; unset if every burst cools away before the next one. */
	TOptional<int32> CountShotsToJam(const FBalanceWeapon& Weapon, const float HeatPerShot, const float Limit, const float Cooling)
	{
		FBalanceWeaponClock Clock(Weapon);
		FWeaponHeat Heat;
		Heat.SetCooling(0.0, Cooling);
		const int32 ShotsPerBurst = FMath::Max(Weapon.Stats.ShotsPerBurst, 1);
		float BurstHeat = 0.f;
		for (int32 Shot = 1;; ++Shot)
		{
			const float Time = Clock.Fire();
			Heat.Add(Time, HeatPerShot, Limit);
			if (Heat.IsJammed(Time))
			{
				return Shot;
			}
			if (Shot % ShotsPerBurst == 0)
			{
				if (Heat.GetHeat(Time) <= BurstHeat)
				{
					return {};
				}
				BurstHeat = Heat.GetHeat(Time);
			}
		}
	}

	/** The setup's items for the build solver, by the same index. */
	TArray<FItemBuildPlacement> MakePlacements(const TConstArrayView<FBalanceSetupItem> Items)
	{
		TArray<FItemBuildPlacement> Placements;
		for (const FBalanceSetupItem& Item : Items)
		{
			Placements.Add({ Item.Location, Item.Rotation, Item.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() });
		}
		return Placements;
	}
}

FBalanceWeapon BalanceItemWeapon::Make(const FItemBuildValues& Values, const UItemAttackAbility& Attack)
{
	FBalanceWeapon Weapon;
	Weapon.Stats = ItemAttackStats::Resolve(Values);
	if (const FShotExplosion Explosion = ItemAttackStats::ResolveExplosion(Values, Attack.Explosion); Explosion.CanExplode())
	{
		Weapon.ExplosionDamage = Explosion.Damage.GetTotal();
	}
	Weapon.NumProjectiles = Attack.Pattern.GetNumProjectiles();
	// A burst per magazine without a pause for the reload: fires on for ever.
	Weapon.MagazineSize = FMath::Max(Weapon.Stats.ShotsPerBurst, 1);
	const float Limit = Values.Get(ItemBuildTags::Item_Property_MaxHeat);
	const float HeatPerShot = Values.Get(ItemBuildTags::Item_Property_HeatPerShot);
	const float Cooling = Values.Get(ItemBuildTags::Item_Property_Cooling);
	if (Limit <= 0.f || HeatPerShot <= 0.f)
	{
		return Weapon;
	}
	if (const TOptional<int32> Shots = BalanceItemWeaponPrivate::CountShotsToJam(Weapon, HeatPerShot, Limit, Cooling))
	{
		Weapon.MagazineSize = *Shots;
		Weapon.ReloadTime = Cooling > 0.f ? Limit / Cooling : UE_BIG_NUMBER;
	}
	return Weapon;
}

const UInventorySlotLayout* BalanceItemWeapon::GetLayout()
{
	const TSoftObjectPtr<UInventorySlotLayout>& Layout = GetDefault<UItemBuildSettings>()->SlotLayout;
	return IsInGameThread() ? Layout.LoadSynchronous() : Layout.Get();
}

TOptional<FBalanceWeapon> BalanceItemWeapon::Find(const TConstArrayView<FBalanceSetupItem> Items)
{
	const UInventorySlotLayout* Layout = GetLayout();
	const FInventorySlot* Slot = Layout ? Layout->Slots.FindByPredicate([](const FInventorySlot& Candidate)
	{
		return Candidate.bOpenAtStart && Candidate.Role == ItemBuildTags::Item_Role_Weapon;
	}) : nullptr;
	if (!Slot)
	{
		return {};
	}
	TArray<FItemBuildPlacement> Placements = BalanceItemWeaponPrivate::MakePlacements(Items);
	int32 Base = Placements.IndexOfByPredicate([Slot](const FItemBuildPlacement& Placed)
	{
		return Placed.Location == Slot->Location && Placed.Build && Placed.Build->HasRole(Slot->Role);
	});
	if (Base == INDEX_NONE && Slot->BuiltInItem)
	{
		Base = Placements.Add({ Slot->Location, 0, Slot->BuiltInItem->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() });
	}
	const FItemBuild_ItemFragment* Build = Placements.IsValidIndex(Base) ? Placements[Base].Build : nullptr;
	const TSubclassOf<UItemAttackAbility> Attack(Build ? Build->Ability.Get() : nullptr);
	if (!Attack)
	{
		return {};
	}
	const UItemBuildSettings& Settings = *GetDefault<UItemBuildSettings>();
	const TArray<FItemUpgradeNode> Nodes = ItemUpgradeTree::Build(Placements, Base, Settings.MaxUpgradeDepth);
	return Make(ItemBuildSolver::Solve(Placements, Nodes, Settings)[0], *Attack.GetDefaultObject());
}
