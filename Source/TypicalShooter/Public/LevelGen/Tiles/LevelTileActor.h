// Common editable and context-aware base for generated tile actors (BiomeSettings T3/T4).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelTileActor.generated.h"

class UMaterialInterface;

/** What the place asks of a tile beyond its role: the prefab adapts itself to it (BiomeSettings T2b). */
UENUM(BlueprintType)
enum class ELevelTileVariant : uint8
{
	Default,
	/** A Wall tile on a face over a drop (a balcony, a bridge): a low railing with a gap instead of a wall. */
	Overlook,
	/** A Floor tile between two blocks: a grate that sight, the camera and shots pass. */
	Grate,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelTileNeighborContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	ELevelTileRole Role = ELevelTileRole::Floor;

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	FIntPoint RelativeCell = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	int32 LayerDelta = 0;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelTileContext
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	ELevelTileVariant Variant = ELevelTileVariant::Default;

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	int32 LevelNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	int32 Seed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	FIntVector Cell = FIntVector::ZeroValue;

	/** Layers of the stack of prefabs this one is a part of (a chamfer is one prefab per layer). */
	UPROPERTY(BlueprintReadOnly, Category = "Tile", meta = (ClampMin = "1"))
	int32 StackLayers = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Tile")
	TArray<FLevelTileNeighborContext> Neighbors;

	UPROPERTY(BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> ThemeMaterial;

	UPROPERTY(BlueprintReadOnly, Category = "Theme")
	FLevelThemeColors ThemeColors;

	UPROPERTY(BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> MaterialOverride;
};

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API ALevelTileActor : public AActor
{
	GENERATED_BODY()

public:
	ALevelTileActor();

	/** What the tile is in a level, the same for every instance of the class (TileActor R2). Not "Role": AActor has its network one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, AssetRegistrySearchable, Category = "Tile", meta = (DisplayName = "Role"))
	ELevelTileRole TileRole = ELevelTileRole::Floor;

	UFUNCTION(BlueprintCallable, Category = "Tile")
	void SetTileContext(const FLevelTileContext& Context);

	UFUNCTION(BlueprintPure, Category = "Tile")
	const FLevelTileContext& GetTileContext() const { return TileContext; }

	UFUNCTION(BlueprintImplementableEvent, Category = "Tile", meta = (DisplayName = "Apply Tile Context"))
	void OnTileContextApplied(const FLevelTileContext& Context);

	/** The component whose meshes wear the level's theme; null = the whole tile. */
	virtual const USceneComponent* GetThemedPart() const { return nullptr; }

#if WITH_EDITOR
	DECLARE_MULTICAST_DELEGATE_OneParam(FOnConstructed, const ALevelTileActor&);
	/** Any tile actor was built again: spawned, compiled, moved in an editor (its blueprint's window draws around it, TileActor R7). */
	static FOnConstructed& OnConstructed();

	/** Of a tile's class (its blueprint's validation): LevelTileValidation::CheckInWorld in a preview world (LevelTiles R6). */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Native reaction to a new context (before the blueprint event): adapt the geometry to it. */
	virtual void HandleTileContext() {}

private:
	UPROPERTY(Transient)
	FLevelTileContext TileContext;
};
