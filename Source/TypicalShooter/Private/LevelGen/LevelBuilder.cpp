#include "LevelGen/LevelBuilder.h"

#include "LevelGen/LevelEdgeSet.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/LevelLayout.h"
#include "LevelGen/LevelTileTemplate.h"

const FName ALevelBuilder::TileTag(TEXT("LevelTile"));
const FName ALevelBuilder::EdgeTag(TEXT("LevelEdge"));

ALevelBuilder::ALevelBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelBuilder::Build(const FLevelLayout& Layout)
{
	Clear();
	const ULevelGenSettings* Settings = GetDefault<ULevelGenSettings>();
	const FLevelGeometry Geometry{Settings->TileSize, Settings->HeightStep};
	for (const FHhAxialCoord& Tile : Layout.Graph.GetTiles())
	{
		const FLevelTilePlacement* Placement = Layout.Placements.Find(Tile);
		if (Placement && Placement->Template)
		{
			const FTransform Transform = Geometry.GetTileTransform(Tile, Layout.Heights.FindRef(Tile), Placement->Rotation);
			SpawnPiece(Placement->Template->Prefab, Transform, TileTag);
		}
	}
	for (const FLevelEdge& Edge : Layout.Edges)
	{
		const FLevelEdgePiece* Piece = EdgeSet ? EdgeSet->FindPiece(Edge.Kind, FMath::Abs(Edge.FloorHere - Edge.FloorThere)) : nullptr;
		if (Piece)
		{
			SpawnPiece(Piece->Prefab, Geometry.GetEdgeTransform(Edge), EdgeTag);
		}
	}
}

void ALevelBuilder::Clear()
{
	for (AActor* Actor : BuiltActors)
	{
		if (IsValid(Actor))
		{
			Actor->Destroy();
		}
	}
	BuiltActors.Reset();
}

void ALevelBuilder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Clear();
	Super::EndPlay(EndPlayReason);
}

AActor* ALevelBuilder::SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform, const FName Tag)
{
	UClass* Class = Prefab.LoadSynchronous();
	if (!Class || !GetWorld())
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = GetWorld()->SpawnActor<AActor>(Class, Transform, Params);
	if (Actor)
	{
		Actor->Tags.Add(Tag);
		BuiltActors.Add(Actor);
	}
	return Actor;
}
