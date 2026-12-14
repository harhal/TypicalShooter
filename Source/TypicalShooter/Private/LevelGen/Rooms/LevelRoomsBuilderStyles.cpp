// ALevelRoomsBuilder: room styles (Run R12, LevelGenerationRules A9) — a style per room by its kind (on clients too); an
// arena's fight waves are rolled from its style.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelCoreTile.h"

void ALevelRoomsBuilder::PickRoomStyles()
{
	RoomStyles.Reset();
	const TArray<const ULevelCoreTile*> BlockCores = LevelRoomCores::GetBlockCores(CorePlacements, TArray<const ULevelCoreTile*>(Cores), Layout.Blocks.Num());
	const TArray<const ULevelArenaStyle*> Styles = LevelRoomStyles::Pick(Biome->Rooms, Layout, BlockCores);
	for (int32 Block = 0; Block < Styles.Num(); ++Block)
	{
		RoomStyles.Add(Styles[Block]);
	}
}

void ALevelRoomsBuilder::ApplyArenaStyle(ALevelArena& Arena, const int32 Block, FRandomStream& Random) const
{
	// Only an arena fights with its style; a corridor's / normal room's arena (follow-ups) keeps the biome's pool.
	const bool bArena = Layout.Blocks.IsValidIndex(Block) && Layout.Blocks[Block].IsArena();
	const ULevelArenaStyle* Style = bArena ? GetRoomStyle(Block) : nullptr;
	if (!Style)
	{
		return;
	}
	Arena.Style = Style;
	if (!Style->Encounter)
	{
		return;
	}
	TArray<FEnemyWave> Waves = LevelArenaWaves::Roll(*Style->Encounter, GetEnemyLevel(), Random);
	if (!Waves.IsEmpty())
	{
		Arena.Waves = MoveTemp(Waves);
	}
}
