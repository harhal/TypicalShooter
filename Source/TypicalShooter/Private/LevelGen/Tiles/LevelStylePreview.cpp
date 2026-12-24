// A theme on the tile workshop map (LevelTiles R8).

#include "LevelGen/Tiles/LevelStylePreview.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Tiles/LevelStylePreviewLayout.h"
#include "LevelGen/LevelTheme.h"

ALevelStylePreview::ALevelStylePreview()
{
	bIsEditorOnlyActor = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelStylePreview::Rebuild()
{
	ClearPieces();
	if (!GetWorld())
	{
		return;
	}
	const ULevelRoomStyle* Corridors = Biome ? Biome->Rooms.CorridorStyle.Get() : nullptr;
	FLevelPieceSpawner Spawner(*GetWorld(), FLevelRoomGeometry::FromSettings());
	Spawner.Owner = this;
	Spawner.Origin = GetActorTransform();
	Spawner.bTransient = true;
	Spawner.TileSet = TileSet ? TileSet.Get() : Corridors ? Corridors->TileSet.Get() : nullptr;
	// Built as soon as it appears, before the editor gives it a set.
	if (!Spawner.TileSet)
	{
		return;
	}
	Spawner.Theme = Theme ? Theme.Get() : Biome ? Biome->Theme.Get() : nullptr;
	Spawner.SpawnAll(LevelRoomPieces::Collect(LevelStylePreviewLayout::Make()), Seed);
	Pieces.Append(Spawner.GetSpawned());
}

void ALevelStylePreview::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

void ALevelStylePreview::Destroyed()
{
	ClearPieces();
	Super::Destroyed();
}

void ALevelStylePreview::ClearPieces()
{
	for (AActor* Piece : Pieces)
	{
		if (IsValid(Piece))
		{
			Piece->Destroy();
		}
	}
	Pieces.Reset();
}
