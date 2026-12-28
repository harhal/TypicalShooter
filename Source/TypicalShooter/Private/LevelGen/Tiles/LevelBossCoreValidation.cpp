#include "LevelGen/Tiles/LevelBossCoreValidation.h"

#include "Content/ProblemText.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Rooms/LevelRoomTemplates.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelBossCoreValidationImpl
{
	/** There is floor in the core, and every cell of it is reached from the others. */
	bool IsWalkable(const FLevelArenaCoreOption& Core)
	{
		FLevelRoomLayout Layout;
		const int32 Arena = LevelRooms::AddTemplateBlock(Layout, ELevelRoomKind::BossArena, Core.Cells, 0, {Core.Entry});
		const FLevelBlock& Block = Layout.Blocks[Arena];
		return Block.Blocking.Num() < Block.Cells.Num() && LevelRooms::IsArenaWalkable(Layout, Arena, TSet<FLevelCell>(Block.Blocking));
	}
}

void LevelBossCoreValidation::Check(const ULevelBossArenaStyle& Style, TArray<FLevelTileIssue>& Issues)
{
	if (Style.Height == ELevelRoomHeight::TwoLayer)
	{
		Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s is two layers high: a boss arena's core has one, make it one layer or tall."), *Style.GetName())});
	}
	const TArray<FLevelArenaCoreOption> Cores = LevelRoomStyles::GetCores(Style);
	if (!Cores.ContainsByPredicate([](const FLevelArenaCoreOption& Core) { return Core.Weight > 0.f; }))
	{
		Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s has no usable core: the boss arena has no shape and no level is built."), *Style.GetName())});
	}
	for (const FLevelArenaCoreOption& Core : Cores)
	{
		if (!LevelBossCoreValidationImpl::IsWalkable(Core))
		{
			const FLevelTileSetEntry& Entry = Style.TileSet->FindRole(ELevelTileRole::Core)->Entries[Core.Entry];
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: the core %s is not walkable; its passable cells have to be joined."),
				*Style.GetName(), *Entry.TileClass.GetAssetName())});
		}
	}
}
