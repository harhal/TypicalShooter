// What the grid shows about items and their builds (ItemUpgrades R38, R38a-R38c): the ports of every item and what is connected to
// them, free places for upgrades, the slots. Plain data made from a container and the builds of its owner; widgets only draw it.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Hex/HexFaces.h"
#include "HhAxialCoord.h"
#include "UObject/WeakObjectPtr.h"

class UInventoryItem;
class UItemBuildComponent;

struct FItemPortDisplay
{
	/** With the item's rotation. */
	EHexFace Face = EHexFace::Right;
	/** Role of the upgrades or tag of the items it takes. */
	FGameplayTag Takes;
	/** An item at the port works for this one. */
	bool bConnected = false;

	bool operator==(const FItemPortDisplay&) const = default;
};

struct FItemCellDisplay
{
	FHhAxialCoord Location;
	TWeakObjectPtr<UInventoryItem> Item;
	TArray<FItemPortDisplay> Ports;
	/** Unset without a rarity. */
	TOptional<FLinearColor> Rarity;
	/** It could work in a build but does not. */
	bool bIdle = false;
	/** The slot's own item: it works while nothing of the slot's role lies there and can't be taken. */
	bool bBuiltIn = false;

	bool operator==(const FItemCellDisplay&) const = default;
};

/** An empty open cell at ports of working items. */
struct FItemPlaceDisplay
{
	FHhAxialCoord Location;
	/** Everything the ports around it take, each once. */
	TArray<FGameplayTag> Takes;

	bool operator==(const FItemPlaceDisplay&) const = default;
};

struct FItemSlotDisplay
{
	FHhAxialCoord Location;
	FGameplayTag Role;

	bool operator==(const FItemSlotDisplay&) const = default;
};

struct TYPICALSHOOTER_API FItemGridDisplay
{
	TArray<FItemCellDisplay> Cells;
	TArray<FItemPlaceDisplay> Places;
	/** In open cells. */
	TArray<FItemSlotDisplay> Slots;
	/** Cells that do not work now and the ones fuses protect from that (IchorAndBomb R25, R26). */
	TArray<FHhAxialCoord> Disabled;
	TArray<FHhAxialCoord> Protected;

	const FItemCellDisplay* FindCell(const FHhAxialCoord& Location) const;
	bool operator==(const FItemGridDisplay&) const = default;
};

namespace ItemGridDisplay
{
	/** Builds = the builds counted from the same items; null for a container that has none: its items are never idle. */
	TYPICALSHOOTER_API FItemGridDisplay Build(TConstArrayView<TPair<UInventoryItem*, FHhAxialCoord>> Items, const UItemBuildComponent* Builds);

	/** Cells where Item would work: slots of its roles, places that take it. */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> FindFits(const FItemGridDisplay& Display, const UInventoryItem& Item);
}
