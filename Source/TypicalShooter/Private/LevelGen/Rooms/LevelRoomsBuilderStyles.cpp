// ALevelRoomsBuilder: arena styles (Run R12) — a style per arena by its kind (on clients too), the fight's waves rolled from it.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "Loot/LootRandom.h"

namespace LevelRoomsBuilderStyles
{
	/** A weighted pick among the entries with a style; nullptr if none. */
	const ULevelArenaStyle* Pick(const TArray<FLevelArenaStyleEntry>& Entries, FRandomStream& Random)
	{
		TArray<float> Weights;
		for (const FLevelArenaStyleEntry& Entry : Entries)
		{
			Weights.Add(Entry.Style ? Entry.Weight : 0.f);
		}
		const int32 Index = LootRandom::PickWeightedIndex(Random, Weights);
		return Index == INDEX_NONE ? nullptr : Entries[Index].Style.Get();
	}
}

void ALevelRoomsBuilder::PickArenaStyles()
{
	ArenaStyles.Reset();
	FRandomStream Random(HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(FStringView(TEXT("LevelRoomArenaStyles")))));
	const FLevelRoomsBiome& Set = Biome->Rooms;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		const TArray<FLevelArenaStyleEntry>& Entries = Block.Kind == ELevelRoomKind::BigArena ? Set.BigArenaStyles : Set.SmallArenaStyles;
		ArenaStyles.Add(Block.IsArena() ? LevelRoomsBuilderStyles::Pick(Entries, Random) : nullptr);
	}
}

void ALevelRoomsBuilder::ApplyArenaStyle(ALevelArena& Arena, const int32 Block, FRandomStream& Random) const
{
	const ULevelArenaStyle* Style = ArenaStyles.IsValidIndex(Block) ? ArenaStyles[Block].Get() : nullptr;
	if (!Style)
	{
		return;
	}
	Arena.Style = Style;
	TArray<FEnemyWave> Waves = LevelArenaWaves::Roll(*Style, GetEnemyLevel(), Random);
	if (!Waves.IsEmpty())
	{
		Arena.Waves = MoveTemp(Waves);
	}
}
