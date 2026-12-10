// A level tile (LevelTiles R1, R6).

#include "LevelGen/Tiles/LevelTile.h"

#if WITH_EDITOR
#include "PreviewScene.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

EDataValidationResult ULevelTile::IsDataValid(FDataValidationContext& Context) const
{
	FPreviewScene Scene;
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckInWorld(*Scene.GetWorld(), *this, FLevelRoomGeometry::FromSettings());
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(Issues, Context));
}
#endif
