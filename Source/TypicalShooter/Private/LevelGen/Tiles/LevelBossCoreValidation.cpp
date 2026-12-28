#include "LevelGen/Tiles/LevelBossCoreValidation.h"

#include "Content/ProblemText.h"
#include "LevelGen/Rooms/LevelArenaOptions.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelCell.h"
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

	bool HasRun(const TSet<FLevelCell>& Passable, const ELevelCellDir Dir, const int32 MinCells)
	{
		for (const FLevelCell& First : Passable)
		{
			int32 Length = 0;
			for (FLevelCell Cell = First; Passable.Contains(Cell) && Length < MinCells; Cell = LevelCells::GetNeighbor(Cell, Dir))
			{
				++Length;
			}
			if (Length >= MinCells)
			{
				return true;
			}
		}
		return false;
	}

	/** What the boss needs and Core has not. */
	void CheckFight(const ULevelBossArenaStyle& Style, const FLevelArenaCoreOption& Core, const FString& Name, TArray<FLevelTileIssue>& Issues)
	{
		const int32 Pillars = LevelBossCoreValidation::CountPillars(Core);
		if (Pillars < Style.MinPillars)
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: the core %s has %d pillars (Cover cells), its boss needs %d."),
				*Style.GetName(), *Name, Pillars, Style.MinPillars)});
		}
		const int32 Runs = LevelBossCoreValidation::CountRunDirections(Core, Style.MinRunCells);
		if (Runs < Style.MinRunDirections)
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: the core %s has straight runs of %d cells in %d directions, its boss needs %d."),
				*Style.GetName(), *Name, Style.MinRunCells, Runs, Style.MinRunDirections)});
		}
	}
}

int32 LevelBossCoreValidation::CountPillars(const FLevelArenaCoreOption& Core)
{
	int32 Pillars = 0;
	for (const FLevelTileCell& Cell : Core.Cells)
	{
		Pillars += Cell.Role == ELevelTileCellRole::Cover ? 1 : 0;
	}
	return Pillars;
}

int32 LevelBossCoreValidation::CountRunDirections(const FLevelArenaCoreOption& Core, const int32 MinCells)
{
	TSet<FLevelCell> Passable;
	for (const FLevelTileCell& Cell : Core.Cells)
	{
		if (!LevelTileCells::IsBlocking(Cell.Role))
		{
			Passable.Add(FLevelCell(Cell.Offset, 0));
		}
	}
	int32 Directions = 0;
	// The opposite three are the same rows.
	for (const ELevelCellDir Dir : {ELevelCellDir::Right, ELevelCellDir::BottomRight, ELevelCellDir::BottomLeft})
	{
		Directions += LevelBossCoreValidationImpl::HasRun(Passable, Dir, MinCells) ? 1 : 0;
	}
	return Directions;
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
		const FString Name = Style.TileSet->FindRole(ELevelTileRole::Core)->Entries[Core.Entry].TileClass.GetAssetName();
		LevelBossCoreValidationImpl::CheckFight(Style, Core, Name, Issues);
		if (!LevelBossCoreValidationImpl::IsWalkable(Core))
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: the core %s is not walkable; its passable cells have to be joined."),
				*Style.GetName(), *Name)});
		}
	}
}
