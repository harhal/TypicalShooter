// The look of an item in a cell of the inventory grid (ItemUpgrades R38a-R38c): Project Settings -> Game -> Item Cells. Sizes and distances are
// in hex sizes (centre to corner).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ItemCellSettings.generated.h"

class UTexture2D;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Item Cells"))
class TYPICALSHOOTER_API UItemCellSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }
	static const UItemCellSettings& Get() { return *GetDefault<UItemCellSettings>(); }

	/** The metal frame, the same for every item: fills the cell. */
	UPROPERTY(Config, EditAnywhere, Category = "Item")
	TSoftObjectPtr<UTexture2D> Frame;

	/** The hexagon in the frame, white: it takes the colour of the rarity. Fills the cell too. */
	UPROPERTY(Config, EditAnywhere, Category = "Item")
	TSoftObjectPtr<UTexture2D> Plate;

	/** Opacity of an item that works nowhere. */
	UPROPERTY(Config, EditAnywhere, Category = "Item", meta = (ClampMin = 0, ClampMax = 1))
	float IdleOpacity = 0.f;

	/** Side of the icon of what a port takes and its distance from the centre of the cell. */
	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 0))
	float PortIconSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Ports", meta = (ClampMin = 0))
	float PortIconDistance = 0.f;

	/** Slid out, pointing to the left: its base is at the left end, the end in the upgrade's cell at the right one. White. */
	UPROPERTY(Config, EditAnywhere, Category = "Arrows")
	TSoftObjectPtr<UTexture2D> Arrow;

	/** Size of the picture; from the centre of the base to its near end. */
	UPROPERTY(Config, EditAnywhere, Category = "Arrows")
	FVector2D ArrowSize = FVector2D::ZeroVector;

	UPROPERTY(Config, EditAnywhere, Category = "Arrows", meta = (ClampMin = 0))
	float ArrowDistance = 0.f;

	/** Share of the length seen while it is folded. */
	UPROPERTY(Config, EditAnywhere, Category = "Arrows", meta = (ClampMin = 0, ClampMax = 1))
	float ArrowFolded = 0.f;

	/** How long it slides. */
	UPROPERTY(Config, EditAnywhere, Category = "Arrows", meta = (ClampMin = 0, Units = "s"))
	float ArrowTime = 0.f;

	/** The outline of an empty place for an upgrade and of a slot: centre to corner. */
	UPROPERTY(Config, EditAnywhere, Category = "Places", meta = (ClampMin = 0))
	float PlaceOutline = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Places", meta = (ClampMin = 0))
	float SlotOutline = 0.f;

	/** The outline of a place is drawn by this share of an edge from each corner, the middle is left out. */
	UPROPERTY(Config, EditAnywhere, Category = "Places", meta = (ClampMin = 0, ClampMax = 0.5))
	float PlaceDash = 0.f;

	/** Side of the icon of an empty place or slot; several stand in a row and share the width. */
	UPROPERTY(Config, EditAnywhere, Category = "Places", meta = (ClampMin = 0))
	float PlaceIconSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Places", meta = (ClampMin = 0, ClampMax = 1))
	float PlaceOpacity = 0.f;

	/** The fill over a cell that does not work: centre to corner, its colour with opacity. */
	UPROPERTY(Config, EditAnywhere, Category = "Outage", meta = (ClampMin = 0))
	float DisabledFill = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Outage")
	FLinearColor DisabledColor = FLinearColor::Transparent;

	/** The outline of a cell a fuse protects: centre to corner. */
	UPROPERTY(Config, EditAnywhere, Category = "Outage", meta = (ClampMin = 0))
	float ProtectedOutline = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Outage")
	FLinearColor ProtectedColor = FLinearColor::Transparent;
};
