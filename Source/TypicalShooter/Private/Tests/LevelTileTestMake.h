// A tile's data as an object of its own, to change and check without a class for every case.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "LevelTileTestPieces.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelTileTest
{
	/** Of Class (none = what the builder needs for the role), saying it is a tile of Role. */
	inline ALevelTileActor* MakeTile(const ELevelTileRole Role, UClass* Class = nullptr)
	{
		Class = Class ? Class : LevelTiles::GetPrefabClass(Role);
		if (Class->HasAnyClassFlags(CLASS_Abstract))
		{
			Class = ALevelTileTestPiece::StaticClass();
		}
		ALevelTileActor* Tile = NewObject<ALevelTileActor>(GetTransientPackage(), Class);
		Tile->TileRole = Role;
		return Tile;
	}

	/** Plain tiles of different classes. */
	inline TArray<TSoftClassPtr<ALevelTileActor>> GetPieces()
	{
		return {ALevelTileTestPiece::StaticClass(), ALevelTileTestPieceB::StaticClass(), ALevelTileTestPieceC::StaticClass(),
			ALevelTileTestPieceD::StaticClass(), ALevelTileTestPieceE::StaticClass(), ALevelTileTestPieceF::StaticClass()};
	}
}

#endif
