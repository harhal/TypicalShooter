#include "LevelGen/Rooms/LevelRoomStyles.h"

#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "Loot/LootRandom.h"

namespace LevelRoomStylesImpl
{
	/** A weighted pick among the entries with a style; nullptr if none. */
	const ULevelArenaStyle* PickEntry(const TArray<FLevelArenaStyleEntry>& Entries, FRandomStream& Random)
	{
		TArray<float> Weights;
		for (const FLevelArenaStyleEntry& Entry : Entries)
		{
			Weights.Add(Entry.Style ? Entry.Weight : 0.f);
		}
		const int32 Index = LootRandom::PickWeightedIndex(Random, Weights);
		return Index == INDEX_NONE ? nullptr : Entries[Index].Style.Get();
	}

	FRandomStream MakeStream(const int32 Seed, const TCHAR* Name)
	{
		return FRandomStream(HashCombine(GetTypeHash(Seed), GetTypeHash(FStringView(Name))));
	}
}

const TArray<FLevelArenaStyleEntry>* LevelRoomStyles::GetEntries(const FLevelRoomsBiome& Biome, const ELevelRoomKind Kind)
{
	switch (Kind)
	{
	case ELevelRoomKind::BigArena: return &Biome.BigArenaStyles;
	case ELevelRoomKind::SmallArena: return &Biome.SmallArenaStyles;
	case ELevelRoomKind::Normal: return &Biome.NormalRoomStyles;
	case ELevelRoomKind::Shop: return &Biome.ShopStyles;
	case ELevelRoomKind::Secret: return &Biome.RewardRoomStyles;
	default: return nullptr;
	}
}

TArray<const ULevelArenaStyle*> LevelRoomStyles::Pick(const FLevelRoomsBiome& Biome, const FLevelRoomLayout& Layout)
{
	using namespace LevelRoomStylesImpl;
	FRandomStream ArenaRandom = MakeStream(Layout.Seed, TEXT("LevelRoomArenaStyles"));
	FRandomStream RoomRandom = MakeStream(Layout.Seed, TEXT("LevelRoomStyles"));
	TArray<const ULevelArenaStyle*> Result;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		const TArray<FLevelArenaStyleEntry>* Entries = GetEntries(Biome, Block.Kind);
		Result.Add(Entries ? PickEntry(*Entries, Block.IsArena() ? ArenaRandom : RoomRandom) : nullptr);
	}
	return Result;
}
