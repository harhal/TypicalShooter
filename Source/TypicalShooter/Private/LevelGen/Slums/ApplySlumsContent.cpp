// Slums content entry of ApplyLevelGenContent (SlumsBiome R7).

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

bool SlumsContent::Apply()
{
	const ULevelTileStyle* Style = MakeStyle(MakeMaterials());
	int32 Errors = 0;
	for (const FLevelTileIssue& Issue : LevelTileValidation::CheckStyle(*Style))
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: %s: %s"), *Style->GetName(), *Issue.Message);
		++Errors;
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: slums style %s, %d errors"), *Style->GetName(), Errors);
	return Errors == 0;
}

#endif
