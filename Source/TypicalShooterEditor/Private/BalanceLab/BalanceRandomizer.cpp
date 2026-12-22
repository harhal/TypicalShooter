#include "BalanceLab/BalanceRandomizer.h"

#include "BalanceLab/BalanceSetup.h"
#include "BalanceLab/BalanceWeaponClock.h"
#include "HhGridFunctions.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootItemTemplate.h"
#include "Loot/LootOriginFragment.h"
#include "Loot/LootRarity.h"
#include "Loot/LootTable.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/ReceiverSlots.h"
#include "TypicalShooterCharacter.h"

namespace BalanceRandomizerPrivate
{
	constexpr int32 NumMoves = 600;
	/** Worth of a working grenade or shield as a share of the weapon. */
	constexpr float AbilityWorth = 0.5f;

	/** One random change of a layout; it can be taken back. */
	class FLayout
	{
	public:
		FLayout(TArray<FBalanceSetupItem>& InItems, TArray<int32>& InSources, const int32 InNumPlaced, const int32 InNumCells)
			: Items(InItems), Sources(InSources), NumPlaced(InNumPlaced), NumCells(InNumCells)
		{
		}

		void Move(FRandomStream& Random)
		{
			Moved = Random.RandHelper(NumPlaced);
			Replaced = INDEX_NONE;
			if (Items.Num() > NumPlaced && Random.FRand() < 0.3f)
			{
				Replaced = NumPlaced + Random.RandHelper(Items.Num() - NumPlaced);
				SwapItems();
			}
			OldLocation = Items[Moved].Location;
			OldRotation = Items[Moved].Rotation;
			Items[Moved].Rotation = Random.RandHelper(6);
			const FHhAxialCoord Target = PickCell(Items[Moved], Random);
			Other = FindPlaced(Target);
			if (Other != INDEX_NONE)
			{
				Items[Other].Location = OldLocation;
			}
			Items[Moved].Location = Target;
		}

		void TakeBack()
		{
			if (Other != INDEX_NONE)
			{
				Items[Other].Location = Items[Moved].Location;
			}
			Items[Moved].Location = OldLocation;
			Items[Moved].Rotation = OldRotation;
			if (Replaced != INDEX_NONE)
			{
				SwapItems();
			}
		}

	private:
		/** The items change places, the cells stay. */
		void SwapItems()
		{
			Swap(Items[Moved], Items[Replaced]);
			Swap(Items[Moved].Location, Items[Replaced].Location);
			Swap(Sources[Moved], Sources[Replaced]);
		}

		/** Stay and only turn, go to the receiver's own slot, or anywhere. */
		FHhAxialCoord PickCell(const FBalanceSetupItem& Item, FRandomStream& Random) const
		{
			const float Choice = Random.FRand();
			if (Choice < 0.3f)
			{
				return Item.Location;
			}
			const FPowerGrid_ItemFragment* Power = Item.Manifest.GetFragmentOfType<FPowerGrid_ItemFragment>();
			if (Choice < 0.6f && Power && Power->ItemType == EPowerItemType::Receiver)
			{
				return ReceiverSlots::GetLocation(Power->Receiver.Type);
			}
			return UHhGridFunctions::MakeHexAxialCoordFromSpiral(Random.RandHelper(NumCells));
		}

		int32 FindPlaced(const FHhAxialCoord& Cell) const
		{
			for (int32 Index = 0; Index < NumPlaced; ++Index)
			{
				if (Index != Moved && Items[Index].Location == Cell)
				{
					return Index;
				}
			}
			return INDEX_NONE;
		}

		TArray<FBalanceSetupItem>& Items;
		TArray<int32>& Sources;
		int32 NumPlaced;
		int32 NumCells;
		int32 Moved = 0;
		int32 Other = INDEX_NONE;
		int32 Replaced = INDEX_NONE;
		FHhAxialCoord OldLocation;
		int32 OldRotation = 0;
	};
}

TArray<FBalancePresetItem> BalanceRandomizer::RollItems(const ULootTable& Table, const int32 Level, const int32 Count, const int32 Seed)
{
	TArray<FBalancePresetItem> Items;
	FRandomStream Random(Seed);
	// A table may give nothing but junk: give up after a while.
	for (int32 Roll = 0; Roll < Count * 10 && Items.Num() < Count; ++Roll)
	{
		for (const FInventoryItemManifest& Manifest : Table.Roll(Level, static_cast<int32>(Random.GetUnsignedInt())))
		{
			const FLootOrigin_ItemFragment* Origin = Manifest.GetFragmentOfType<FLootOrigin_ItemFragment>();
			if (Origin && Origin->Template && Items.Num() < Count)
			{
				FBalancePresetItem& Item = Items.AddDefaulted_GetRef();
				Item.Template = const_cast<ULootItemTemplate*>(Origin->Template.Get());
				Item.Rarity = const_cast<ULootRarity*>(Origin->Rarity.Get());
				Item.Seed = Origin->Seed;
			}
		}
	}
	return Items;
}

float BalanceRandomizer::GetScore(const FBalanceSetupStats& Stats)
{
	if (!Stats.Weapon.IsSet())
	{
		return 0.f;
	}
	const FBalanceWeapon& Weapon = *Stats.Weapon;
	FBalanceWeaponClock Clock(Weapon);
	const int32 Shots = FMath::Max(Weapon.MagazineSize, 1);
	for (int32 Shot = 0; Shot < Shots; ++Shot)
	{
		Clock.Fire();
	}
	const float Crits = 1.f + CharacterStats::CritChance(Stats.Bonuses.Get(ECharacterStat::CritChance))
		* (CharacterStats::CritMultiplier(Stats.Bonuses.Get(ECharacterStat::CritDamage)) - 1.f);
	const float Damage = Weapon.Stats.Damage.GetTotal() * Weapon.NumProjectiles * Shots * Crits;
	const float DamagePerSecond = Damage / FMath::Max(Clock.GetNextShotTime(), 0.05f);
	const float Abilities = 1.f + BalanceRandomizerPrivate::AbilityWorth * ((Stats.Grenade.IsSet() ? 1 : 0) + (Stats.Shield.IsSet() ? 1 : 0));
	return DamagePerSecond * Abilities / (1.f - CharacterStats::ArmorReduction(Stats.Bonuses.Get(ECharacterStat::Armor)));
}

TArray<FBalanceSetupItem> BalanceRandomizer::Arrange(TArray<FBalanceSetupItem> Items, const int32 GridRadius, const int32 Seed, TArray<int32>* SourceIndices)
{
	using namespace BalanceRandomizerPrivate;
	const int32 NumCells = UHhGridFunctions::GetHexSpiralLength(GridRadius);
	const int32 NumPlaced = FMath::Min(Items.Num(), NumCells);
	TArray<int32> Sources;
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		Sources.Add(Index);
	}
	if (NumPlaced > 0)
	{
		FRandomStream Random(Seed);
		FLayout Layout(Items, Sources, NumPlaced, NumCells);
		auto Score = [&Items, NumPlaced] { return GetScore(BalanceSetup::Resolve(MakeArrayView(Items).Left(NumPlaced))); };
		float Best = Score();
		for (int32 Move = 0; Move < NumMoves; ++Move)
		{
			Layout.Move(Random);
			const float Moved = Score();
			if (Moved < Best)
			{
				Layout.TakeBack();
			}
			else
			{
				Best = Moved;
			}
		}
	}
	Items.SetNum(NumPlaced);
	Sources.SetNum(NumPlaced);
	if (SourceIndices)
	{
		*SourceIndices = MoveTemp(Sources);
	}
	return Items;
}

TArray<FBalanceSetupItem> BalanceRandomizer::Gather(const UBalancePreset& Character, const TArray<FBalancePresetItem>& Rolled, const int32 Level)
{
	TArray<FBalanceSetupItem> Items;
	if (Character.Character)
	{
		for (const FStartingInventoryItem& Item : Character.Character.GetDefaultObject()->GetStartingItems())
		{
			Items.Add({ Item.Manifest, Item.Location });
		}
	}
	int32 Cell = 0;
	for (const FBalancePresetItem& Item : Rolled)
	{
		FHhAxialCoord Location = UHhGridFunctions::MakeHexAxialCoordFromSpiral(Cell);
		while (Items.ContainsByPredicate([&Location](const FBalanceSetupItem& Other) { return Other.Location == Location; }))
		{
			Location = UHhGridFunctions::MakeHexAxialCoordFromSpiral(++Cell);
		}
		Items.Add({ LootGenerator::Generate(*Item.Template, { Level, Item.Seed, Item.Rarity }), Location });
	}
	return Items;
}

void BalanceRandomizer::RollInto(UBalancePreset& Preset, const ULootTable& Table, const int32 NumItems, const int32 Seed)
{
	const TArray<FBalancePresetItem> Rolled = RollItems(Table, Preset.LootLevel, NumItems, Seed);
	const TArray<FBalanceSetupItem> Gathered = Gather(Preset, Rolled, Preset.LootLevel);
	const int32 NumStarting = Gathered.Num() - Rolled.Num();
	TArray<int32> Sources;
	const TArray<FBalanceSetupItem> Arranged = Arrange(Gathered, Preset.GridRadius, Seed, &Sources);
	Preset.bUseStartingItems = false;
	Preset.Items.Reset();
	for (int32 Index = 0; Index < Arranged.Num(); ++Index)
	{
		FBalancePresetItem& Item = Preset.Items.Emplace_GetRef(Sources[Index] >= NumStarting ? Rolled[Sources[Index] - NumStarting] : FBalancePresetItem());
		if (!Item.Template)
		{
			Item.Manifest = Arranged[Index].Manifest;
		}
		Item.Location = Arranged[Index].Location;
		Item.Rotation = Arranged[Index].Rotation;
	}
}
