// ALevelRoomsBuilder: arena styles (Run R12) — a style per arena by its kind, the fight's waves rolled from it.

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

void ALevelRoomsBuilder::ApplyArenaStyle(ALevelArena& Arena, const ELevelRoomKind Kind, FRandomStream& Random) const
{
	const FLevelRoomsBiome& Set = Biome->Rooms;
	const TArray<FLevelArenaStyleEntry>& Entries = Kind == ELevelRoomKind::BigArena ? Set.BigArenaStyles : Set.SmallArenaStyles;
	const ULevelArenaStyle* Style = LevelRoomsBuilderStyles::Pick(Entries, Random);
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
