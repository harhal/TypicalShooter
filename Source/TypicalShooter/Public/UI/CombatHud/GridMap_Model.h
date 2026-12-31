// Combat HUD, map of the inventory grid (MVP, IchorAndBomb R25, R27): what every cell is and does now. Implemented by
// UGridMapStatusComponent.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "UI/CombatHud/SlotHeat_Model.h"
#include "UObject/Interface.h"
#include "GridMap_Model.generated.h"

struct FGridMapCell
{
	FHhAxialCoord Location;
	/** In an open area. */
	bool bOpen = false;
	/** Of the kind or the role of the item in it; unset = empty. */
	TOptional<FLinearColor> Item;
	bool bDisabled = false;
	/** By a fuse. */
	bool bProtected = false;
};

/** An open slot. */
struct FGridMapSlot
{
	FHhAxialCoord Location;
	/** Of its role. */
	FLinearColor Color = FLinearColor::White;
	/** Only the numbers, no texts. */
	FHudSlotHeat Heat;
};

struct FGridMap
{
	/** Every cell of the full grid; empty = there is no such grid. */
	TArray<FGridMapCell> Cells;
	TArray<FGridMapSlot> Slots;
	int32 Radius = 0;
	/** The owner is covered with NeoPlasma. */
	bool bPlasmed = false;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UGridMap_Model : public UInterface
{
	GENERATED_BODY()
};

class IGridMap_Model
{
	GENERATED_BODY()
public:
	virtual FGridMap GetGridMap() const = 0;
	/** Fires when it changes other than by the even cooling (server and clients). */
	virtual FSimpleMulticastDelegate& GetGridMapChangedDelegate() = 0;
};
