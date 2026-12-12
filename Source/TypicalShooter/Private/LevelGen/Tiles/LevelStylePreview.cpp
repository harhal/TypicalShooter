// A style on the tile workshop map (LevelTiles R8).

#include "LevelGen/Tiles/LevelStylePreview.h"

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"
#include "LevelGen/Tiles/LevelStylePreviewLayout.h"
#include "LevelGen/Tiles/LevelTileStyle.h"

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
	FLevelRoomsBiome Rooms = Biome ? Biome->Rooms : FLevelRoomsBiome();
	if (TileSet)
	{
		Rooms.TileSet = TileSet;
	}
	const FLevelVisualTheme Theme = Style ? Style->Theme : Biome ? Biome->GetTheme() : FLevelVisualTheme();
	FLevelPieceSpawner Spawner(*GetWorld(), Rooms, FLevelRoomGeometry::FromSettings());
	Spawner.Owner = this;
	Spawner.Origin = GetActorTransform();
	Spawner.bTransient = true;
	Spawner.GetTheme = [&Theme](const FLevelRoomPiece&) { return Theme; };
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
