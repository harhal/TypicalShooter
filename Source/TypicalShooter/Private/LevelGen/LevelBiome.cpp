#include "LevelGen/LevelBiome.h"

#include "LevelGen/LevelTileTemplate.h"

TArray<const ULevelTileTemplate*> ULevelBiome::GetTemplates() const
{
	TArray<const ULevelTileTemplate*> Result;
	for (const TObjectPtr<const ULevelTileTemplate>& Template : Templates)
	{
		if (Template)
		{
			Result.Add(Template);
		}
	}
	return Result;
}
