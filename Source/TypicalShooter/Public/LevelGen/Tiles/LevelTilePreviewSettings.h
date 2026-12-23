// Looks of the editor previews of tiles, cores and themes (Project Settings -> Game -> Level Tile Preview).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelTilePreviewSettings.generated.h"

/** A block of the theme preview's mini level. */
USTRUCT()
struct FLevelPreviewBlock
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Theme level")
	ELevelRoomKind Kind = ELevelRoomKind::Corridor;

	UPROPERTY(EditAnywhere, Category = "Theme level")
	TArray<FIntVector> Cells;

	/** The air of a tall room. */
	UPROPERTY(EditAnywhere, Category = "Theme level")
	TArray<FIntVector> Air;
};

/** A door between two neighbouring cells of it. */
USTRUCT()
struct FLevelPreviewDoor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Theme level")
	FIntVector From = FIntVector::ZeroValue;

	UPROPERTY(EditAnywhere, Category = "Theme level")
	FIntVector To = FIntVector::ZeroValue;

	UPROPERTY(EditAnywhere, Category = "Theme level")
	ELevelDoorState State = ELevelDoorState::Open;
};

/** A railing: Cell looks over the neighbouring air Over. */
USTRUCT()
struct FLevelPreviewOverlook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Theme level")
	FIntVector Cell = FIntVector::ZeroValue;

	UPROPERTY(EditAnywhere, Category = "Theme level")
	FIntVector Over = FIntVector::ZeroValue;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Tile Preview"))
class TYPICALSHOOTER_API ULevelTilePreviewSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const ULevelTilePreviewSettings& Get() { return *GetDefault<ULevelTilePreviewSettings>(); }

	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FLinearColor CellColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FLinearColor NeighborColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FLinearColor FaceColor = FLinearColor::White;

	/** The arrow of the tile's front. */
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FLinearColor FrontColor = FLinearColor::White;

	/** The space the tile may take: it passes the checks / it does not. */
	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FLinearColor ValidColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Lines")
	FLinearColor ErrorColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Lines", meta = (ClampMin = 0))
	float LineThickness = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Lines", meta = (ClampMin = 0, Units = "cm"))
	float ArrowLength = 0.f;

	/** Head of the front arrow: its length and half of its width. */
	UPROPERTY(Config, EditAnywhere, Category = "Lines", meta = (Units = "cm"))
	FVector2D ArrowHead = FVector2D::ZeroVector;

	/** Colours of a core's cells, in the preview and in the cell editor (CoreEditor R4). */
	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	TMap<ELevelTileCellRole, FLinearColor> CellRoleColors;

	/** The fill leaves the cell's rim to the outline. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float CellFillScale = 0.f;

	/** Height of a cell's marks over the floor. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, Units = "cm"))
	float CellLift = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float CellOutlineThickness = 0.f;

	/** Arrows of the points and slots of a prefab. */
	UPROPERTY(Config, EditAnywhere, Category = "Points")
	FColor RewardArrowColor = FColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Points")
	FColor SpawnArrowColor = FColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Points")
	FColor SlotArrowColor = FColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Points", meta = (ClampMin = 0))
	float PointArrowSize = 0.f;

	/** The mini level a theme is shown on (LevelTiles R8): every structural tile role. Cells are (Q, R, layer). */
	UPROPERTY(Config, EditAnywhere, Category = "Theme level")
	int32 LevelRadius = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Theme level")
	int32 LevelLayers = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Theme level")
	TArray<FLevelPreviewBlock> LevelBlocks;

	UPROPERTY(Config, EditAnywhere, Category = "Theme level")
	TArray<FLevelPreviewDoor> LevelDoors;

	/** Railings. */
	UPROPERTY(Config, EditAnywhere, Category = "Theme level")
	TArray<FLevelPreviewOverlook> LevelOverlooks;

	/** Cells with a grated floor. */
	UPROPERTY(Config, EditAnywhere, Category = "Theme level")
	TArray<FIntVector> LevelGrates;
};
