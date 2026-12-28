#include "BalanceLab/BalanceSetup.h"

#include "BalanceLab/BalanceItemShield.h"
#include "BalanceLab/BalanceItemWeapon.h"
#include "PowerGrid/PowerEffectsFragment.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerGridSolver.h"
#include "PowerGrid/PowerResourceFragment.h"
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
		/** Indices in Items of the sources feeding it. */
		TArray<int32> Sources;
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
				ItemPower.Sources.Add(NodeItems[Source]);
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

	/** The setup's sources and what they refill from; SupplySources = item index -> index in the supply. */
	FBalanceSupply MakeSupply(const TConstArrayView<FBalanceSetupItem> Items, TMap<int32, int32>& SupplySources)
	{
		FBalanceSupply Supply;
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			const FPowerGrid_ItemFragment* Power = Items[Index].Manifest.GetFragmentOfType<FPowerGrid_ItemFragment>();
			if (Power && Power->ItemType == EPowerItemType::Source)
			{
				SupplySources.Add(Index, Supply.Sources.Add(Power->Source));
			}
			if (const FPowerResource_ItemFragment* Resource = Items[Index].Manifest.GetFragmentOfType<FPowerResource_ItemFragment>())
			{
				++(Resource->Kind == EPowerResourceKind::Battery ? Supply.NumBatteries : Supply.NumSouls);
			}
		}
		return Supply;
	}

	/** Lets the sources of Power pay for Receiver; returns how many of them have charges. */
	int32 AddReceiver(FBalanceSupply& Supply, const FPowerReceiverParams& Receiver, const FItemPower& Power, const TMap<int32, int32>& SupplySources)
	{
		FBalanceSupply::FReceiver& Entry = Supply.Receivers.Add(Receiver.Type);
		Entry.RequiredPower = Receiver.RequiredPower;
		int32 NumCharged = 0;
		for (const int32 Item : Power.Sources)
		{
			const int32 Source = SupplySources[Item];
			Entry.Sources.Add(Source);
			NumCharged += Supply.Sources[Source].UsesCharge() ? 1 : 0;
		}
		return NumCharged;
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
	TMap<int32, int32> SupplySources;
	Stats.Supply = MakeSupply(Items, SupplySources);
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
		const int32 NumChargedSources = AddReceiver(Stats.Supply, *Receiver, Power[Index], SupplySources);
		switch (Receiver->Type)
		{
		case EReceiverSlot::Weapon:
			Stats.Weapon = MakeWeapon(*Receiver, Stats.Bonuses);
			Stats.Weapon->NumChargedSources = NumChargedSources;
			break;
		case EReceiverSlot::Grenade:
			Stats.Grenade = Receiver->Grenade;
			break;
		case EReceiverSlot::Shield:
			Stats.Shield = FShieldSnapshot::Make(Receiver->Shield, Stats.Bonuses);
			break;
		}
	}
	BalanceItemShield::AddTo(Stats, Items);
	if (!Stats.Weapon.IsSet())
	{
		Stats.Weapon = BalanceItemWeapon::Find(Items);
	}
	return Stats;
}
