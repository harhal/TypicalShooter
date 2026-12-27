// ALevelRoomsBuilder: room styles (Run R12, LevelGenerationRules A9, BiomeSettings R5, RunBiomes R8) — a style per block by its kind
// (on clients too); an arena's fight waves are rolled from its style's encounter,
// the boss arena's is the boss of the biome's tier (BossArena R5, R6).

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

void ALevelRoomsBuilder::PickRoomStyles()
{
	RoomStyles.Reset();
	for (const ULevelRoomStyle* Style : LevelRoomStyles::Pick(Biome->Rooms, Layout))
	{
		RoomStyles.Add(Style);
	}
	ApplyExitLiftStyles();
}

void ALevelRoomsBuilder::ApplyExitLiftStyles()
{
	TArray<int32> Blocks = {Layout.MainExit};
	for (const FLevelBonusElevator& Spot : Layout.BonusElevators)
	{
		Blocks.Add(Spot.Block);
	}
	for (int32 Index = 0; Index < Blocks.Num(); ++Index)
	{
		const ULevelBiome* Next = ExitBiomes.IsValidIndex(Index) ? ExitBiomes[Index].Get() : nullptr;
		const ULevelRoomStyle* Lift = Next ? Next->Rooms.ElevatorStyle.Get() : nullptr;
		if (Lift && RoomStyles.IsValidIndex(Blocks[Index]))
		{
			RoomStyles[Blocks[Index]] = Lift;
		}
	}
}

void ALevelRoomsBuilder::ApplyArenaStyle(ALevelArena& Arena, const int32 Block, FRandomStream& Random) const
{
	// Null for a corridor hosting a puzzle: no fight there (BiomeSettings R6b).
	const ULevelArenaStyle* ArenaStyle = GetArenaStyle(Block);
	Arena.Style = ArenaStyle;
	if ((Rooms.bFinale || Layout.Blocks[Block].Kind == ELevelRoomKind::BossArena) && GetBossClass())
	{
		Arena.Waves = MakeBossWaves();
		return;
	}
	if (!ArenaStyle || !ArenaStyle->Encounter)
	{
		return;
	}
	TArray<FEnemyWave> Waves = LevelArenaWaves::Roll(*ArenaStyle->Encounter, GetEnemyLevel(), Random);
	if (!Waves.IsEmpty())
	{
		Arena.Waves = MoveTemp(Waves);
	}
}
