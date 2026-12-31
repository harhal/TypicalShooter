#include "BalanceLab/BalanceItemWeapon.h"

#include "BalanceLab/BalanceItemBuild.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceWeaponClock.h"
#include "ItemAbilities/ItemAttackAbility.h"
#include "ItemAbilities/ItemAttackStats.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSolver.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemAbilities/SlotCoolingAbility.h"
#include "ItemBuild/SlotHeat.h"
#include "TypicalShooterCharacter.h"

namespace BalanceItemWeaponPrivate
{
	/** What the cooling button of the lab's player adds per second. */
	float GetActiveCooling()
	{
		const TSoftClassPtr<ATypicalShooterCharacter>& Character = UBalanceLabSettings::Get().Character;
		const UClass* Class = IsInGameThread() ? Character.LoadSynchronous() : Character.Get();
		const TSubclassOf<USlotCoolingAbility> Ability(Class ? Class->GetDefaultObject<ATypicalShooterCharacter>()->GetWeaponCoolingAbility().Get() : nullptr);
		return Ability ? Ability.GetDefaultObject()->ActiveCooling : 0.f;
	}

	/** Shots until the heat reaches Limit, the trigger kept pressed; unset if every burst cools away before the next one. */
	TOptional<int32> CountShotsToJam(const FBalanceWeapon& Weapon, const float HeatPerShot, const float Limit, const float Cooling)
	{
		FBalanceWeaponClock Clock(Weapon);
		FSlotHeat Heat;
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
}

FBalanceWeapon BalanceItemWeapon::Make(const FItemBuildValues& Values, const UItemAttackAbility& Attack, const float ActiveCooling)
{
	FBalanceWeapon Weapon;
	Weapon.Stats = ItemAttackStats::Resolve(Values);
	if (const FShotExplosion Explosion = ItemAttackStats::ResolveExplosion(Values, Attack.Explosion); Explosion.CanExplode())
	{
		Weapon.ExplosionDamage = Explosion.Damage.GetTotal();
	}
	Weapon.NumProjectiles = Attack.Pattern.GetNumProjectiles();
	Weapon.CritChance = Values.Get(ItemBuildTags::Item_Property_CritChance);
	Weapon.CritDamage = Values.Get(ItemBuildTags::Item_Property_CritDamage);
	const float Limit = Values.Get(ItemBuildTags::Item_Property_MaxHeat);
	const float HeatPerShot = Values.Get(ItemBuildTags::Item_Property_HeatPerShot);
	const float Cooling = Values.Get(ItemBuildTags::Item_Property_Cooling);
	if (Limit <= 0.f || HeatPerShot <= 0.f)
	{
		return Weapon;
	}
	if (const TOptional<int32> Shots = BalanceItemWeaponPrivate::CountShotsToJam(Weapon, HeatPerShot, Limit, Cooling))
	{
		Weapon.ShotsToJam = *Shots;
		const float JammedCooling = Cooling + ActiveCooling;
		Weapon.JamTime = JammedCooling > 0.f ? Limit / JammedCooling : UE_BIG_NUMBER;
	}
	return Weapon;
}

TOptional<FBalanceWeapon> BalanceItemWeapon::Find(const TConstArrayView<FBalanceSetupItem> Items)
{
	const UInventorySlotLayout* Layout = BalanceItemBuild::GetLayout();
	const FInventorySlot* Slot = Layout ? Layout->Slots.FindByPredicate([](const FInventorySlot& Candidate)
	{
		return Candidate.bOpenAtStart && Candidate.Role == ItemBuildTags::Item_Role_Weapon;
	}) : nullptr;
	const TOptional<FBalanceItemBuild> Build = Slot ? BalanceItemBuild::Find(Items, *Slot) : TOptional<FBalanceItemBuild>();
	const TSubclassOf<UItemAttackAbility> Attack(Build ? Build->Base->Ability.Get() : nullptr);
	return Attack ? Make(Build->Values, *Attack.GetDefaultObject(), BalanceItemWeaponPrivate::GetActiveCooling()) : TOptional<FBalanceWeapon>();
}
