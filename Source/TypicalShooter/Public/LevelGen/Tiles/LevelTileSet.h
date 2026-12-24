// A biome's level tiles to pick pieces from (LevelTiles R2).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelTileSet.generated.h"

class ALevelTileActor;

/** A tile candidate and its relative chance among entries of the same role. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelTileSetEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile", meta = (AssetBundles = "Client,Server"))
	TObjectPtr<const ULevelTile> Tile;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile", meta = (ClampMin = 0))
	float Weight = 1.f;

	/** The tile's actor; soft: a set does not load the prefabs of its tiles (TileActor R3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tile")
	TSoftClassPtr<ALevelTileActor> TileClass;
};

/** Candidates for one placement role. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelTileSetRole
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles")
	ELevelTileRole Role = ELevelTileRole::Floor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles")
	TArray<FLevelTileSetEntry> Entries;

	/** Chance that LevelTiles::Pick takes entry Index: its weight over the total of the usable entries (tile, weight > 0). */
	float GetChance(int32 Index) const;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelTileSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Role-specific candidates and weights. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles")
	TArray<FLevelTileSetRole> Roles;

	/** What stands in the slots of the rooms' tiles, doors and cores (BiomeSettings R18). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slots", meta = (TitleProperty = "Object"))
	TArray<FLevelSlotObjectEntry> SlotObjects;

	void AddSlotObject(const ULevelSlotObject* Object, float Weight = 1.f);

	/** Adds a tile to the group for its role. */
	void AddTile(const ULevelTile* Tile, float Weight = 1.f);

	/** The group of Role; nullptr if the set has none. */
	const FLevelTileSetRole* FindRole(ELevelTileRole Role) const;

	/** Flattened read-only view for previews and editor tools. */
	TArray<TObjectPtr<const ULevelTile>> GetTiles() const;

#if WITH_EDITOR
	/** LevelTileValidation::CheckSet (LevelTiles R6); the tiles validate themselves. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
