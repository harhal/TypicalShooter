// The chamfer prefabs of the grey template set, for tests that need a real one.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace ChamferTestContent
{
	inline UClass* Find(const bool bNiche)
	{
		const ULevelTileSet* Set = GetDefault<ULevelGenSettings>()->TemplateTileSet.LoadSynchronous();
		const FLevelTileSetRole* Role = Set ? Set->FindRole(ELevelTileRole::ChamferCorner) : nullptr;
		for (const FLevelTileSetEntry& Entry : Role ? Role->Entries : TArray<FLevelTileSetEntry>())
		{
			UClass* Prefab = Entry.TileClass.LoadSynchronous();
			if (Prefab && LevelSlots::Collect(Prefab).IsEmpty() != bNiche)
			{
				return Prefab;
			}
		}
		return nullptr;
	}

	/** A plain wall. */
	inline UClass* GetPlain() { return Find(false); }

	/** A wall with a slot in its niche. */
	inline UClass* GetNiche() { return Find(true); }
}

#endif
