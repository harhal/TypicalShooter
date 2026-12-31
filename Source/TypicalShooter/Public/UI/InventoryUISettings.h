// Sizes, controls and texts of the inventory screen: Project Settings -> Game -> Inventory UI. Colours and fonts: HUD Style.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Input/GameInputDefinitions.h"
#include "PowerGrid/ReceiverSlots.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "InventoryUISettings.generated.h"

/** A line of the character stats panel. */
USTRUCT()
struct FCharacterSheetStatSetup
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Stats")
	ECharacterStat Stat = ECharacterStat::WeaponDamage;

	UPROPERTY(Config, EditAnywhere, Category = "Stats")
	FText Name;
};

USTRUCT()
struct FCharacterSheetGroupSetup
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Stats")
	FText Title;

	/** Starts with the health row. */
	UPROPERTY(Config, EditAnywhere, Category = "Stats")
	bool bShowHealth = false;

	UPROPERTY(Config, EditAnywhere, Category = "Stats")
	TArray<FCharacterSheetStatSetup> Stats;
};

/** A light of the character's picture. */
USTRUCT()
struct FCharacterPreviewLight
{
	GENERATED_BODY()

	/** From the camera, X = towards the body. */
	UPROPERTY(Config, EditAnywhere, Category = "Light")
	FVector Offset = FVector::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Light", meta = (ClampMin = 0, Units = "cd"))
	float Intensity = 0.f;

	/** In the HUD style's player colour instead of Color. */
	UPROPERTY(Config, EditAnywhere, Category = "Light")
	bool bPlayerColor = false;

	UPROPERTY(Config, EditAnywhere, Category = "Light")
	FLinearColor Color = FLinearColor::White;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Inventory UI"))
class TYPICALSHOOTER_API UInventoryUISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UInventoryUISettings& Get() { return *GetDefault<UInventoryUISettings>(); }

	/** Free space at the edges of the screen, slate units at 1080p like every size here. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float ScreenMargin = 0.f;

	/** Between the cells and the panels. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float PanelGap = 0.f;

	/** Inside a panel, around its content. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float PanelPadding = 0.f;

	/** The line of key hints at the bottom. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float HintsHeight = 0.f;

	/** The panels are at least this wide: on a narrow screen the grid gets smaller instead. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float MinPanelWidth = 0.f;

	/** The "take all" button. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen")
	FVector2D TakeAllSize = FVector2D::ZeroVector;

	/** Icon side in a cell, in hex sizes (centre to corner). */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float IconSize = 0.f;

	/** Icon side of a power grid item: its spokes stay visible around it. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float PowerIconSize = 0.f;

	/** From the centre of a cell to its label, in hex sizes. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float LabelOffset = 0.f;

	/** Power lines, in hex sizes. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float LineThickness = 0.f;

	/** Hex size at which a cell label has the Tiny font as it is; it scales with the cell. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 1))
	float LabelFontHexSize = 1.f;

	/** A cell label never gets smaller than this. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float MinLabelFontSize = 0.f;

	/** Opacity of a cell without anything on it. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float OpenOpacity = 0.f;

	/** Opacity of the highlights: under the mouse, selected, drop target, cursor. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float HoveredOpacity = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float SelectedOpacity = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float DropTargetOpacity = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float CursorOpacity = 0.f;

	/** Cells where a carried item works. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float FitsOpacity = 0.f;

	/** A trace runs between these shares of the way from one cell centre to the other. */
	UPROPERTY(Config, EditAnywhere, Category = "Power Traces", meta = (ClampMin = 0, ClampMax = 1))
	float TraceStart = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Power Traces", meta = (ClampMin = 0, ClampMax = 1))
	float TraceEnd = 0.f;

	/** How far a trace runs beside the line between the centres, as a share of their distance. */
	UPROPERTY(Config, EditAnywhere, Category = "Power Traces", meta = (ClampMin = 0))
	float TraceSide = 0.f;

	/** The cursor moves to a neighbour whose direction is at least this close (cosine) to the pressed one. */
	UPROPERTY(Config, EditAnywhere, Category = "Controls", meta = (ClampMin = 0, ClampMax = 1))
	float MinDirectionCos = 0.f;

	/** Neighbours closer than this in direction are equally good: the cursor keeps its column. */
	UPROPERTY(Config, EditAnywhere, Category = "Controls", meta = (ClampMin = 0))
	float DirectionTolerance = 0.f;

	/** The destroy key is held this long. */
	UPROPERTY(Config, EditAnywhere, Category = "Controls", meta = (ClampMin = 0, Units = "s"))
	float DestroyHoldTime = 0.f;

	/** What the commands are called in the line of key hints. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	TMap<EGameInputAction, FText> KeyHintLabels;

	/** Name of a stack in the item panel: {0} = item, {1} = count. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText StackNameFormat;

	/** Stored charge of a weapon: {0} = rounds, {1} = magazine. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText RoundsFormat;

	/** Stored charge of another receiver. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ReceiverChargedText;

	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ReceiverEmptyText;

	/** State of a battery. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText BatteryChargedText;

	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText BatteryDischargedText;

	/** {0} = power that reaches the item. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText PowerFormat;

	/** {0} = power that reaches the receiver, {1} = power it needs. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ReceiverPowerFormat;

	/** {0} = the power line, {1} = charges of the source, {2} = its capacity. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ChargeFormat;

	/** {0} = the power line, {1} = the stored charge of the receiver. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText StoredChargeFormat;

	/** {0} = item type, {1} = receiver type. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ReceiverTypeFormat;

	/** {0} = threshold, {1} = effects of the step. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText PowerStepFormat;

	/** Between the effects of a step. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText EffectSeparator;

	/** Groups of the stats panel, top to bottom. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Sheet")
	TArray<FCharacterSheetGroupSetup> StatGroups;

	/** The health row, first of its group. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Sheet")
	FText HealthName;

	/** {0} = health, {1} = max health. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Sheet")
	FText HealthRowFormat;

	/** {0} = armor points, {1} = percent of damage they take off. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Sheet")
	FText ArmorRowFormat;

	/** {0} = bonus with its sign. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Sheet")
	FText PercentFormat;

	/** Height the picture has to hold: a person with a margin. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Preview", meta = (ClampMin = 0, Units = "cm"))
	float PreviewVisibleHeight = 0.f;

	/** From the body to the camera. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Preview", meta = (ClampMin = 0, Units = "cm"))
	float PreviewDistance = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Character Preview", meta = (ClampMin = 0, Units = "cm"))
	float PreviewLightRadius = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Character Preview")
	TArray<FCharacterPreviewLight> PreviewLights;

	/** Size of the screen until its first frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen")
	FVector2D DesignSize = FVector2D::UnitVector;

	/** Opacity of the background, of the panels. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0, ClampMax = 1))
	float DimOpacity = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0, ClampMax = 1))
	float PanelOpacity = 0.f;

	/** Thickness of the panels' outline. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float PanelOutline = 0.f;

	/** The grids fill their place, but their hexes never get bigger than this. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float MaxPlayerHexSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float MaxContainerHexSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Screen")
	FText TakeAllText;

	/** The debug button on a closed area of the inventory (ItemUpgrades R28a). */
	UPROPERTY(Config, EditAnywhere, Category = "Screen")
	FText OpenAreaText;

	/** The displayed item: its icon, the width of its texts. */
	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float ItemIconSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Screen", meta = (ClampMin = 0))
	float ItemInfoWidth = 0.f;

	/** Hex size of a grid that is not told one. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 1))
	float DefaultHexSize = 1.f;

	/** Opacity of a cell that waits for a capacity upgrade. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float LockedOpacity = 0.f;

	/** Opacity of the icon being dragged. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float DragIconOpacity = 0.f;

	/** Corner radius of a highlight, in hex sizes. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float HighlightRadius = 0.f;

	/** A highlight is smaller than its cell by this at every side, in hex sizes. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells")
	FVector2D HighlightInset = FVector2D::ZeroVector;

	/** Width of the spokes of a power grid item, in hex sizes. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float SpokeWidth = 0.f;

	/** The fill of an item being destroyed, in hex sizes: the frame of the cell stays visible. */
	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0))
	float DestroyFillRadius = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Cells", meta = (ClampMin = 0, ClampMax = 1))
	float DestroyFillOpacity = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Padlock", meta = (ClampMin = 0, ClampMax = 1))
	float LockOpacity = 0.f;

	/** "Pixels" of the padlock in a hex size. */
	UPROPERTY(Config, EditAnywhere, Category = "Padlock", meta = (ClampMin = 1))
	float LockPixelsPerHex = 1.f;

	/** Boxes of the padlock in its pixels, 0 = centre of the cell. */
	UPROPERTY(Config, EditAnywhere, Category = "Padlock")
	TArray<FBox2D> LockParts;

	/** Marks of the receiver slots on the grid. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	TMap<EReceiverSlot, FText> SlotMarks;

	/** Label of a receiver's cell: {0} = power, {1} = power it needs. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ReceiverLabelFormat;

	/** Label of a cell with charges: {0} = power, {1} = charges, {2} = capacity. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText SourceLabelFormat;

	/** {0} = key. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText KeyCapFormat;

	/** Size of the picture: pixelated like the rest of the HUD. */
	UPROPERTY(Config, EditAnywhere, Category = "Character Preview")
	FIntPoint PreviewPixels = FIntPoint(1, 1);
};
