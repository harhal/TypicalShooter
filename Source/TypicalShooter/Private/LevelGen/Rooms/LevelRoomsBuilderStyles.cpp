// ALevelRoomsBuilder: room styles (Run R12, LevelGenerationRules A9, BiomeSettings R5) — a style per block by its kind
// (on clients too); an arena's fight waves are rolled from its style's encounter.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

void ALevelRoomsBuilder::PickRoomStyles()
{
	RoomStyles.Reset();
	for (const ULevelRoomStyle* Style : LevelRoomStyles::Pick(Biome->Rooms, Layout))
	{
		RoomStyles.Add(Style);
	}
}

void ALevelRoomsBuilder::ApplyArenaStyle(ALevelArena& Arena, const int32 Block, FRandomStream& Random) const
{
	const bool bArena = Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena();
	const ULevelRoomStyle* RoomStyle = GetRoomStyle(Block);
	if (!RoomStyle || (!bArena && !Arena.bOnlyFollowUps))
	{
		return;
	}
	Arena.Style = bArena ? GetArenaStyle(Block) : nullptr;
	if (!RoomStyle->Encounter)
	{
		return;
	}
	TArray<FEnemyWave> Waves = LevelArenaWaves::Roll(*RoomStyle->Encounter, GetEnemyLevel(), Random);
	if (!Waves.IsEmpty())
	{
		Arena.Waves = MoveTemp(Waves);
	}
}
