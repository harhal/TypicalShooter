// A level tile (LevelTiles R1, R6).

#include "LevelGen/Tiles/LevelTile.h"

#if WITH_EDITOR
#include "PreviewScene.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Misc/DataValidation.h"

namespace LevelTileDataValidation
{
	EDataValidationResult Report(const TArray<FLevelTileIssue>& Issues, FDataValidationContext& Context)
	{
		EDataValidationResult Result = EDataValidationResult::Valid;
		for (const FLevelTileIssue& Issue : Issues)
		{
			if (Issue.Severity == ELevelTileIssueSeverity::Error)
			{
				Context.AddError(FText::FromString(Issue.Message));
				Result = EDataValidationResult::Invalid;
			}
			else
			{
				Context.AddWarning(FText::FromString(Issue.Message));
			}
		}
		return Result;
	}
}

EDataValidationResult ULevelTile::IsDataValid(FDataValidationContext& Context) const
{
	FPreviewScene Scene;
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckInWorld(*Scene.GetWorld(), *this, FLevelRoomGeometry::FromSettings());
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileDataValidation::Report(Issues, Context));
}
#endif
