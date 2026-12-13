// ALevelRoomsBuilder: arena styles (Run R12) — a style per arena by its kind (on clients too), the fight's waves rolled from it.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelArenaWaves.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"

void ALevelRoomsBuilder::PickArenaStyles()
{
	ArenaStyles.Reset();
	const TArray<const ULevelArenaStyle*> Styles = LevelRoomStyles::Pick(Biome->Rooms, Layout);
	for (int32 Block = 0; Block < Styles.Num(); ++Block)
	{
		ArenaStyles.Add(Layout.Blocks[Block].IsArena() ? Styles[Block] : nullptr);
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
