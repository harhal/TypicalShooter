// Project-wide level generation settings (Project Settings -> Game -> Level Generation).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelGenSettings.generated.h"

class ULevelTileSet;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Generation"))
class TYPICALSHOOTER_API ULevelGenSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const ULevelGenSettings& Get() { return *GetDefault<ULevelGenSettings>(); }

	/** Distance between the centres of two neighbouring tiles (= the tile's width across its flat sides), cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Geometry", meta = (ClampMin = 100, Units = "cm"))
	float TileSize = 0.f;

	/** Height of one layer of a layered (rooms) level, cm: floor to floor. */
	UPROPERTY(Config, EditAnywhere, Category = "Geometry", meta = (ClampMin = 100, Units = "cm"))
	float LayerHeight = 0.f;

	/** Seeds tried before generation gives up. */
	UPROPERTY(Config, EditAnywhere, Category = "Generation", meta = (ClampMin = 1))
	int32 MaxAttempts = 0;

	/** Loot level of a level built outside a run (in a run the run level decides). */
	UPROPERTY(Config, EditAnywhere, Category = "Rewards", meta = (ClampMin = 1, ClampMax = 100))
	int32 DefaultLootLevel = 1;

	/** Tiles the tile editors start from: parents of new prefabs, the set a style is previewed with. */
	UPROPERTY(Config, EditAnywhere, Category = "Tiles")
	TSoftObjectPtr<ULevelTileSet> TemplateTileSet;

	/** Actor tag of the pieces a level is built of. */
	UPROPERTY(Config, EditAnywhere, Category = "Tiles")
	FName PieceTag;

	/** Length a chamfer prefab is made with; the builder scales it to the chamfer. */
	UPROPERTY(Config, EditAnywhere, Category = "Tiles", meta = (ClampMin = 1, Units = "cm"))
	float ChamferPrefabLength = 1.f;

	/** How far a prefab may stick out of its cell or face, in tile widths. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float SpareShare = 0.f;

	/** The space a wall may take across its face, in tile widths. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float WallThicknessShare = 0.f;

	/** The space of a pillar and of a slot's object, in tile widths. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float PillarWidthShare = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0))
	float SlotSpaceShare = 0.f;

	/** Chamfer ends may overlap their neighbours by about a wall thickness. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0, Units = "cm"))
	float ChamferEndSpare = 0.f;

	/** How far a floor's top may be off the origin. */
	UPROPERTY(Config, EditAnywhere, Category = "Tile checks", meta = (ClampMin = 0, Units = "cm"))
	float FloorTopTolerance = 0.f;
};
