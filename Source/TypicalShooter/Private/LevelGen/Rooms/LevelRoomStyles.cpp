#include "LevelGen/Rooms/LevelRoomStyles.h"

#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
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

	const ULevelArenaStyle* PickCoreStyle(const ULevelCoreTile& Core, FRandomStream& Random)
	{
		TArray<float> Weights;
		for (const FLevelCoreStyle& Entry : Core.Styles)
		{
			Weights.Add(Entry.Style ? Entry.Weight : 0.f);
		}
		const int32 Index = LootRandom::PickWeightedIndex(Random, Weights);
		return Index == INDEX_NONE ? nullptr : Core.Styles[Index].Style.Get();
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

const FLevelRoomStyleOverride* LevelRoomStyles::FindOverride(const FLevelRoomsBiome& Biome, const ULevelArenaStyle* Style)
{
	return Style ? Biome.StyleOverrides.FindByPredicate([Style](const FLevelRoomStyleOverride& Override) { return Override.Style == Style; }) : nullptr;
}

FLevelVisualTheme LevelRoomStyles::GetStyleTheme(const FLevelRoomsBiome& Biome, const ULevelArenaStyle& Style)
{
	const FLevelRoomStyleOverride* Override = FindOverride(Biome, &Style);
	return Override ? LevelVisualTheme::Blend(Style.GetTheme(), Override->Theme, 1.f) : Style.GetTheme();
}

FLevelVisualTheme LevelRoomStyles::GetTheme(const FLevelVisualTheme& BiomeTheme, const FLevelRoomsBiome& Biome, const ULevelArenaStyle* Style)
{
	if (!Style)
	{
		return BiomeTheme;
	}
	const FLevelRoomStyleOverride* Override = FindOverride(Biome, Style);
	const float Weight = Override && Override->bBlendWeight ? Override->BlendWeight : Style->BlendWeight;
	return LevelVisualTheme::Blend(BiomeTheme, GetStyleTheme(Biome, *Style), Weight);
}

const ULevelTileSet* LevelRoomStyles::GetTileSet(const FLevelRoomsBiome& Biome, const ULevelArenaStyle* Style)
{
	const FLevelRoomStyleOverride* Override = FindOverride(Biome, Style);
	return Override && Override->TileSet ? Override->TileSet.Get() : Style ? Style->TileSet.Get() : nullptr;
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

TArray<const ULevelArenaStyle*> LevelRoomStyles::Pick(const FLevelRoomsBiome& Biome, const FLevelRoomLayout& Layout,
	const TArray<const ULevelCoreTile*>& BlockCores)
{
	using namespace LevelRoomStylesImpl;
	TArray<const ULevelArenaStyle*> Result = Pick(Biome, Layout);
	FRandomStream CoreRandom = MakeStream(Layout.Seed, TEXT("LevelRoomCoreStyles"));
	for (int32 Block = 0; Block < Result.Num() && Block < BlockCores.Num(); ++Block)
	{
		if (BlockCores[Block] && !BlockCores[Block]->Styles.IsEmpty())
		{
			if (const ULevelArenaStyle* Style = PickCoreStyle(*BlockCores[Block], CoreRandom))
			{
				Result[Block] = Style;
			}
		}
	}
	return Result;
}
