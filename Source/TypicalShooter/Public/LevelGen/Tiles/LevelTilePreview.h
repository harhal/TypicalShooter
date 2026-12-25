// A tile on a hex cell for the tile workshop map (LevelTiles R7): its prefab where the builder would put it, the cell,
// its neighbours, the piece's face, the origin's +X arrow and the role's envelope (green / red by validation).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelTilePreview.generated.h"

class UChildActorComponent;
class ULevelTileSet;
class ULineBatchComponent;

UCLASS(PrioritizeCategories = "Tile Preview", HideCategories = (Rendering, Physics, Collision, Input, HLOD, Networking, Replication, Cooking, WorldPartition, DataLayers, LevelInstance, ChildActorComponent, Lighting, LOD))
class TYPICALSHOOTER_API ALevelTilePreview : public AActor
{
	GENERATED_BODY()

public:
	ALevelTilePreview();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile Preview", meta = (DisplayName = "Tile"))
	TSubclassOf<ALevelTileActor> TileClass;

	/** Set whose tiles of the same role "Next Variant" steps through. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile Preview")
	TObjectPtr<const ULevelTileSet> Set;

	/** Kind of the room the piece stands in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile Preview")
	ELevelRoomKind RoomKind = ELevelRoomKind::Corridor;

	/** Height of a chamfer in layers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile Preview", meta = (ClampMin = 1, ClampMax = 2))
	int32 LayerCount = 1;

	/** A room core's turn in 60 degree steps, as the builder turns it (its cells turn along). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tile Preview", meta = (ClampMin = 0, ClampMax = 5))
	int32 CoreRotation = 0;

	/** Problems of the tile found by the last rebuild (LevelTileValidation). */
	UPROPERTY(VisibleAnywhere, Transient, Category = "Tile Preview")
	TArray<FString> Issues;

	/** Shows the tile again and checks it; issues go to the log too. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Tile Preview")
	void Validate();

	/** The next tile of the set with the same role (the first one without a tile). */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Tile Preview")
	void NextVariant();

	/** Shows the tile, checks it, draws the lines. */
	void Rebuild();

	/** The shown tile's data: its class's default object; null without one. */
	const ALevelTileActor* GetTile() const;

	AActor* GetPrefabActor() const;
	/** A structure's parts as shown (CoreEditor R6), in Parts order; empty for other tiles. */
	TArray<AActor*> GetPartActors() const;
	const ULineBatchComponent* GetLines() const { return Lines; }
	/** Issues found by the last rebuild, with their severity. */
	const TArray<FLevelTileIssue>& GetIssueList() const { return IssueList; }
	/** A room core's cells as drawn by the last rebuild (anchor at cell (0, 0, 0)); empty for other tiles. */
	const TArray<FLevelPlacedTileCell>& GetCoreCells() const { return CoreCells; }

	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Tile Preview")
	TObjectPtr<UChildActorComponent> Prefab;

	UPROPERTY(VisibleAnywhere, Category = "Tile Preview")
	TObjectPtr<ULineBatchComponent> Lines;

	/** A structure's parts, made again on every rebuild. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UChildActorComponent>> Parts;

	void RebuildParts(const FLevelRoomGeometry& Geometry);

	TArray<FLevelTileIssue> IssueList;
	TArray<FLevelPlacedTileCell> CoreCells;
};
