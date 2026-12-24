// Texts, layouts and looks of the asset editor windows of level tiles, sets and themes: Project Settings -> Game -> Level Tile Editor.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelTileEditorSettings.generated.h"

UENUM()
enum class ELevelTileEditorText : uint8
{
	ThemeAsset,
	AssetCategory,
	TileAsset,
	SetAsset,
	PaintCellUndo,
	EraseCellUndo,
	FromPrefabUndo,
	RoomKindLabel,
	RoomKindTip,
	LayersLabel,
	LayersTip,
	RotationLabel,
	RotationTip,
	CreatePrefab,
	CreatePrefabTip,
	CreatePrefabUndo,
	NextVariant,
	NextVariantTip,
	CellsHint,
	FromPrefab,
	FromPrefabTip,
	NoIssues
};

/** The windows; a multi-cell tile (core, structure) has its own layout of the tile window. */
UENUM()
enum class ELevelTileEditorWindow : uint8
{
	Tile,
	Core,
	Set,
	Theme
};

/** The value's name is the id of the tab in the saved layouts: renaming one needs new Layout names in the settings. */
UENUM()
enum class ELevelTileEditorTab : uint8
{
	Viewport,
	Details,
	Issues,
	Cells,
	Tiles
};

UENUM()
enum class ELevelTileEditorColumn : uint8
{
	Issues,
	Role,
	Name,
	Weight,
	Probability
};

USTRUCT()
struct FLevelTileEditorWindow
{
	GENERATED_BODY()

	/** Id of the window for the editor. */
	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FName Toolkit;

	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FText Title;

	/** Name of the layout saved in the editor's ini; change it when the tabs change. */
	UPROPERTY(Config, EditAnywhere, Category = "Window")
	FName Layout;

	/** Shares of the default layout: the viewport's of the window, the tile list's of the window or the cells' of the side column, the issues' of the side column; the details take the rest. */
	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0, ClampMax = 1))
	float ViewportShare = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0, ClampMax = 1))
	float OwnTabShare = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Window", meta = (ClampMin = 0, ClampMax = 1))
	float IssuesShare = 0.f;
};

USTRUCT()
struct FLevelTileEditorColumn
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Column")
	FText Title;

	/** Share of the list; pixels for the issue icons. */
	UPROPERTY(Config, EditAnywhere, Category = "Column", meta = (ClampMin = 0))
	float Width = 0.f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Tile Editor"))
class TYPICALSHOOTEREDITOR_API ULevelTileEditorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const ULevelTileEditorSettings& Get() { return *GetDefault<ULevelTileEditorSettings>(); }

	UPROPERTY(Config, EditAnywhere, Category = "Windows")
	TMap<ELevelTileEditorWindow, FLevelTileEditorWindow> Windows;

	/** Titles of the tabs. */
	UPROPERTY(Config, EditAnywhere, Category = "Windows")
	TMap<ELevelTileEditorTab, FText> Tabs;

	/** Of the tile list, in this order. */
	UPROPERTY(Config, EditAnywhere, Category = "Windows")
	TMap<ELevelTileEditorColumn, FLevelTileEditorColumn> Columns;

	/** Everything else the windows say. */
	UPROPERTY(Config, EditAnywhere, Category = "Windows")
	TMap<ELevelTileEditorText, FText> Texts;

	/** Section of the engine's asset toolbar the own buttons follow. */
	UPROPERTY(Config, EditAnywhere, Category = "Windows")
	FName ToolbarSection;

	/** Of the assets in the content browser, of the tabs inside the level editor. */
	UPROPERTY(Config, EditAnywhere, Category = "Windows")
	FLinearColor AssetColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Windows")
	FLinearColor TabColor = FLinearColor::White;

	/** Width of a number field in the toolbar. */
	UPROPERTY(Config, EditAnywhere, Category = "Windows", meta = (ClampMin = 0))
	float NumberWidth = 0.f;

	/** Highest chamfer to preview, in layers. */
	UPROPERTY(Config, EditAnywhere, Category = "Windows", meta = (ClampMin = 1))
	int32 MaxLayers = 1;

	/** A new prefab is named after its tile: this prefix off, that one on (Docs/Conventions.md). */
	UPROPERTY(Config, EditAnywhere, Category = "Prefabs")
	FString TilePrefix;

	UPROPERTY(Config, EditAnywhere, Category = "Prefabs")
	FString PrefabPrefix;

	/** Where the camera looks at a new asset from, how far in radii of what is shown, the smallest radius. */
	UPROPERTY(Config, EditAnywhere, Category = "Viewport")
	FVector ViewFrom = FVector::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Viewport", meta = (ClampMin = 0))
	float ViewDistance = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Viewport", meta = (ClampMin = 0, Units = "cm"))
	float MinViewRadius = 0.f;

	/** Rings of cells around the anchor. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	int32 CellRings = 0;

	/** Centre to corner of a cell. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 1))
	float HexSize = 1.f;

	/** Square in the colour of a role. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float SwatchSize = 0.f;

	/** Between a cell and its outline. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float CellInset = 0.f;

	/** Outline of a cell, white under the mouse. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	FLinearColor CellLineColor = FLinearColor::White;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float HoveredCellLineWidth = 1.f;

	/** Black square on the anchor's cell. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float AnchorSize = 0.f;

	/** Mark with the number of puzzle slots: size, top as a share of the cell, where the number starts. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	FVector2D SlotMarkSize = FVector2D::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float SlotMarkTop = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	FVector2D SlotCountOffset = FVector2D::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	FLinearColor SlotMarkColor = FLinearColor::White;

	/** Where a part faces: length as a share of the cell's height, length and half width of the head. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float ArrowLength = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	FVector2D ArrowHead = FVector2D::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float ArrowWidth = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	FLinearColor ArrowColor = FLinearColor::White;
};

namespace LevelTileEditorText
{
	inline const FText& Get(const ELevelTileEditorText Text)
	{
		const FText* Found = ULevelTileEditorSettings::Get().Texts.Find(Text);
		return Found ? *Found : FText::GetEmpty();
	}
}

namespace LevelTileEditorWindows
{
	TYPICALSHOOTEREDITOR_API const FLevelTileEditorWindow& Get(ELevelTileEditorWindow Window);

	/** Id of a tab or a column: the name of its enum value. */
	template <typename T>
	FName GetId(const T Value)
	{
		return FName(StaticEnum<T>()->GetNameStringByValue(static_cast<int64>(Value)));
	}
}
