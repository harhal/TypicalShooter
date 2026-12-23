// The grey prefab of a tile role (the template set's first tile of it), for tests that need a real one.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace TileTestContent
{
	inline UClass* GetPrefab(const ELevelTileRole Role)
	{
		const ULevelTileSet* Set = GetDefault<ULevelGenSettings>()->TemplateTileSet.LoadSynchronous();
		const FLevelTileSetRole* Group = Set ? Set->FindRole(Role) : nullptr;
		const ULevelTile* Tile = Group && !Group->Entries.IsEmpty() ? Group->Entries[0].Tile.Get() : nullptr;
		return Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
	}
}

#endif
