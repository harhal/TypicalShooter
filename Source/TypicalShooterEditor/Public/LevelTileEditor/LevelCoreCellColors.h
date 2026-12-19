// Colours of a core's cell roles in the core editor: the cell grid and the viewport overlay (CoreEditor R4).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileCell.h"

namespace LevelCoreCellColors
{
	TYPICALSHOOTEREDITOR_API FLinearColor Get(ELevelTileCellRole Role);

	/** Every role in display order (the palette). */
	TYPICALSHOOTEREDITOR_API TArray<ELevelTileCellRole> GetRoles();

	TYPICALSHOOTEREDITOR_API FText GetName(ELevelTileCellRole Role);
}
