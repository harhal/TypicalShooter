#include "BalanceLab/BalanceSetup.h"

#include "PowerGrid/PowerEffectsFragment.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerGridSolver.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/WeaponStats.h"

FAttackStats BalanceSetup::ResolveAttack(const TConstArrayView<FAttackStatBonus> BaseStats)
{
	return UAttackAttributeSet::ResolveStats([BaseStats](const EAttackAttribute Attribute)
	{
		// The last value of an attribute wins, as in the game.
		const int32 Index = BaseStats.FindLastByPredicate([Attribute](const FAttackStatBonus& Stat) { return Stat.Attribute == Attribute; });
		return Index != INDEX_NONE ? BaseStats[Index].Value : UAttackAttributeSet::GetDefaultValue(Attribute);
	});
}

namespace BalanceSetupPrivate
{
	/** What the power grid gives an item. */
	struct FItemPower
	{
		int32 Power = 0;
		/** Sources with charges among those feeding it. */
		int32 NumChargedSources = 0;
	};

	/** Parallel to Items; nothing for items outside the power grid. */
	TArray<FItemPower> SolvePower(const TConstArrayView<FBalanceSetupItem> Items)
	{
		TArray<FPowerGridNode> Nodes;
		TArray<int32> NodeItems;
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			if (const FPowerGrid_ItemFragment* Fragment = Items[Index].Manifest.GetFragmentOfType<FPowerGrid_ItemFragment>())
			{
				FPowerGridNode& Node = Nodes.AddDefaulted_GetRef();
				Node.Location = Items[Index].Location;
				Node.Type = Fragment->ItemType;
				Node.OpenFaces = Fragment->GetOpenFaces(Items[Index].Rotation);
				Node.SourcePower = Fragment->Source.Power;
				NodeItems.Add(Index);
			}
		}
		TArray<FItemPower> Power;
		Power.AddDefaulted(Items.Num());
		const FPowerGridSolution Solution = PowerGridSolver::Solve(Nodes);
		for (int32 Node = 0; Node < NodeItems.Num(); ++Node)
		{
			FItemPower& ItemPower = Power[NodeItems[Node]];
			ItemPower.Power = Solution.Nodes[Node].Power;
			for (const int32 Source : Solution.Nodes[Node].Sources)
			{
				const FPowerGrid_ItemFragment* Fragment = Items[NodeItems[Source]].Manifest.GetFragmentOfType<FPowerGrid_ItemFragment>();
				ItemPower.NumChargedSources += Fragment->Source.UsesCharge() ? 1 : 0;
			}
		}
		return Power;
	}

	/** Adds the steps of Item reached with Power (power grid R13). */
	void AddReachedSteps(const FBalanceSetupItem& Item, const int32 Power, FBalanceSetupStats& Stats)
	{
		const FPowerEffects_ItemFragment* Fragment = Item.Manifest.GetFragmentOfType<FPowerEffects_ItemFragment>();
		if (!Fragment)
		{
			return;
		}
		for (const FPowerThresholdEffect& Step : Fragment->Effects)
		{
			if (Step.Threshold > Power)
			{
				continue;
			}
			Stats.bHasUncountedEffects |= Step.CharacterEffect != nullptr;
			for (const FCharacterStatBonus& Bonus : Step.StatBonuses)
			{
				Stats.Bonuses.Add(Bonus.Stat, Bonus.Value);
			}
		}
	}

	/** Parameters of Item if it is a receiver working where it lies: in the slot of its type, fed enough. */
	const FPowerReceiverParams* FindWorkingReceiver(const FBalanceSetupItem& Item, const int32 Power)
	{
		const FPowerGrid_ItemFragment* Fragment = Item.Manifest.GetFragmentOfType<FPowerGrid_ItemFragment>();
		if (!Fragment || Fragment->ItemType != EPowerItemType::Receiver)
		{
			return nullptr;
		}
		const TOptional<EReceiverSlot> Slot = ReceiverSlots::GetSlotAt(Item.Location);
		return Slot == Fragment->Receiver.Type && Power >= Fragment->Receiver.RequiredPower ? &Fragment->Receiver : nullptr;
	}

	FBalanceWeapon MakeWeapon(const FPowerReceiverParams& Receiver, const FCharacterStatValues& Bonuses)
	{
		FBalanceWeapon Weapon;
		Weapon.Stats = BalanceSetup::ResolveAttack(Receiver.BaseStats);
		WeaponStats::Apply(Weapon.Stats, Bonuses);
		const TSubclassOf<UAttackGameplayAbility> Attack(*Receiver.Ability);
		Weapon.NumProjectiles = Attack ? Attack.GetDefaultObject()->Pattern.GetNumProjectiles() : 1;
		Weapon.MagazineSize = Receiver.MagazineSize;
		Weapon.ReloadTime = Receiver.ReloadTime;
		return Weapon;
	}
}

FBalanceSetupStats BalanceSetup::Resolve(const TConstArrayView<FBalanceSetupItem> Items)
{
	using namespace BalanceSetupPrivate;
	FBalanceSetupStats Stats;
	const TArray<FItemPower> Power = SolvePower(Items);
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		AddReachedSteps(Items[Index], Power[Index].Power, Stats);
	}
	// After all bonuses: the receivers use their sum.
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const FPowerReceiverParams* Receiver = FindWorkingReceiver(Items[Index], Power[Index].Power);
		if (!Receiver)
		{
			continue;
		}
		switch (Receiver->Type)
		{
		case EReceiverSlot::Weapon:
			Stats.Weapon = MakeWeapon(*Receiver, Stats.Bonuses);
			Stats.Weapon->NumChargedSources = Power[Index].NumChargedSources;
			break;
		case EReceiverSlot::Grenade:
			Stats.Grenade = Receiver->Grenade;
			break;
		case EReceiverSlot::Shield:
			Stats.Shield = FShieldSnapshot::Make(Receiver->Shield, Stats.Bonuses);
			break;
		}
	}
	return Stats;
}
