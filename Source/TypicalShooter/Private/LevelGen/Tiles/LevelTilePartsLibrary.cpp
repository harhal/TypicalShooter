#include "LevelGen/Tiles/LevelTilePartsLibrary.h"

#include "LevelGen/Tiles/LevelTileParts.h"

void ULevelTilePartsLibrary::ShowParts(const USceneComponent* Group, const bool bShown)
{
	if (Group)
	{
		LevelTileParts::SetShown(*Group, bShown);
	}
}
