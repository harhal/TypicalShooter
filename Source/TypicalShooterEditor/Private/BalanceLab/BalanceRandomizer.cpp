#include "BalanceLab/BalanceRandomizer.h"

#include "BalanceLab/BalanceItemBuild.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"
#include "BalanceLab/BalanceWeaponClock.h"
#include "Hex/HexFaces.h"
#include "HhGridFunctions.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Loot/LootGenerator.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootOriginFragment.h"
#include "Loot/LootRarity.h"
#include "Loot/LootTable.h"
#include "TypicalShooterCharacter.h"

namespace BalanceRandomizerPrivate
{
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
			if (Items.Num() > NumPlaced && Random.FRand() < UBalanceLabSettings::Get().ReplaceChance)
			{
				Replaced = NumPlaced + Random.RandHelper(Items.Num() - NumPlaced);
				SwapItems();
			}
			OldLocation = Items[Moved].Location;
			OldRotation = Items[Moved].Rotation;
			Items[Moved].Rotation = Random.RandHelper(HexFaces::Num);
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

		/** Stay and only turn, go to a slot of the item's role, or anywhere. */
		FHhAxialCoord PickCell(const FBalanceSetupItem& Item, FRandomStream& Random) const
		{
			const UBalanceLabSettings& Settings = UBalanceLabSettings::Get();
			const float Choice = Random.FRand();
			if (Choice < Settings.TurnChance)
			{
				return Item.Location;
			}
			if (Choice < Settings.TurnChance + Settings.OwnSlotChance)
			{
				if (const TArray<FHhAxialCoord> Slots = FindOwnSlots(Item); !Slots.IsEmpty())
				{
					return Slots[Random.RandHelper(Slots.Num())];
				}
			}
			return UHhGridFunctions::MakeHexAxialCoordFromSpiral(Random.RandHelper(NumCells));
		}

		/** Slots on the grid where the item may be the base. */
		TArray<FHhAxialCoord> FindOwnSlots(const FBalanceSetupItem& Item) const
		{
			TArray<FHhAxialCoord> Slots;
			const UInventorySlotLayout* Layout = BalanceItemBuild::GetLayout();
			const FItemBuild_ItemFragment* Build = Item.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>();
			for (const FInventorySlot& Slot : Layout && Build ? MakeArrayView(Layout->Slots) : TConstArrayView<FInventorySlot>())
			{
				if (Build->HasRole(Slot.Role) && UHhGridFunctions::GetHexSpiralLength(UHhGridFunctions::GetHexDistance(Slot.Location, FHhAxialCoord())) <= NumCells)
				{
					Slots.Add(Slot.Location);
				}
			}
			return Slots;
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
	const int32 MaxRolls = Count * UBalanceLabSettings::Get().RollsPerItem;
	for (int32 Roll = 0; Roll < MaxRolls && Items.Num() < Count; ++Roll)
	{
		for (const FInventoryItemManifest& Manifest : Table.Roll(Level, static_cast<int32>(Random.GetUnsignedInt())))
		{
			const FLootOrigin_ItemFragment* Origin = Manifest.GetFragmentOfType<FLootOrigin_ItemFragment>();
			if (Origin && Origin->Item && Items.Num() < Count)
			{
				FBalancePresetItem& Item = Items.AddDefaulted_GetRef();
				Item.Item = const_cast<UItemDefinition*>(Origin->Item.Get());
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
	const float Damage = Weapon.GetHitDamage() * Weapon.NumProjectiles * Shots * Crits;
	const float DamagePerSecond = Damage / FMath::Max(Clock.GetNextShotTime(), UBalanceLabSettings::Get().MinInterval);
	const float Abilities = 1.f + UBalanceLabSettings::Get().AbilityWorth * ((Stats.Grenade.IsSet() ? 1 : 0) + (Stats.Shield.IsSet() || Stats.ItemShield.IsSet() ? 1 : 0));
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
		const int32 NumMoves = UBalanceLabSettings::Get().NumMoves;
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
		Items.Add({ LootGenerator::Generate(*Item.Item, { Level, Item.Seed, Item.Rarity }), Location });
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
		if (!Item.Item)
		{
			Item.Manifest = Arranged[Index].Manifest;
		}
		Item.Location = Arranged[Index].Location;
		Item.Rotation = Arranged[Index].Rotation;
	}
}
