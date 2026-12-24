#include "LevelGen/Tiles/LevelStructureValidation.h"

#include "Content/ProblemText.h"
#include "LevelGen/Tiles/LevelStructureTile.h"

namespace LevelStructureValidationPrivate
{
	TOptional<ELevelTileCellRole> GetRoleAt(const ULevelStructureTile& Structure, const FHhAxialCoord& Offset)
	{
		for (const FLevelPlacedTileCell& Cell : Structure.GetPlacedCells(FLevelCell(0, 0, 0), 0))
		{
			if (Cell.Cell.Hex == Offset)
			{
				return Cell.Role;
			}
		}
		return {};
	}

	void CheckPart(const ULevelStructureTile& Structure, const int32 Index, TArray<FLevelTileIssue>& Issues)
	{
		const FLevelStructurePart& Part = Structure.Parts[Index];
		if (Part.Prefab.IsNull())
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Part %d has no prefab."), Index)});
		}
		const TOptional<ELevelTileCellRole> Role = GetRoleAt(Structure, Part.Offset);
		if (!Role.IsSet())
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("Part %d stands on (%d, %d), off the structure's cells."),
				Index, Part.Offset.CellCoord.X, Part.Offset.CellCoord.Y)});
		}
		else if (*Role == ELevelTileCellRole::Free)
		{
			Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("Part %d stands on the Free cell (%d, %d): other tiles may take it."),
				Index, Part.Offset.CellCoord.X, Part.Offset.CellCoord.Y)});
		}
	}
}

TArray<FLevelTileIssue> LevelStructureValidation::Check(const ULevelTile& Tile)
{
	TArray<FLevelTileIssue> Issues;
	const ULevelStructureTile* Structure = Cast<ULevelStructureTile>(&Tile);
	if (!Structure)
	{
		Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The Structure role needs a structure tile asset (ULevelStructureTile)."))});
		return Issues;
	}
	if (Structure->Parts.IsEmpty())
	{
		Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The structure has no parts."))});
	}
	for (int32 Index = 0; Index < Structure->Parts.Num(); ++Index)
	{
		LevelStructureValidationPrivate::CheckPart(*Structure, Index, Issues);
	}
	return Issues;
}
