// Cells of an inventory whose items do not work for a while (IchorAndBomb R21-R26): a spot around one cell, less what fuses protect. The
// inventory keeps the spot (UInventoryComponent::GetDisabledCells), fuses are counted here from the items lying in it.

#pragma once

#include "CoreMinimal.h"
#include "HhAxialCoord.h"
#include "ItemFragment.h"
#include "CellOutage.generated.h"

class UInventoryComponent;
class UInventoryItem;
struct FRandomStream;

/** A fuse: it and the cells around it are never disabled. Works in any open cell. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FFuse_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	/** Rings of cells around it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment", meta = (ClampMin = 0))
	int32 Radius = 0;
};

namespace CellOutage
{
	using FPlacedItem = TPair<UInventoryItem*, FHhAxialCoord>;

	/** The cells of a grid of GridRadius within SpotRadius of a random one of them. */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> PickSpot(int32 GridRadius, int32 SpotRadius, const FRandomStream& Stream);

	/** Cells of Inventory that fuses among Items protect, each once. */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> GetProtected(const UInventoryComponent& Inventory, TConstArrayView<FPlacedItem> Items);

	/** Cells of Inventory that do not work with Items lying in it. */
	TYPICALSHOOTER_API TArray<FHhAxialCoord> GetDisabled(const UInventoryComponent& Inventory, TConstArrayView<FPlacedItem> Items);

	/** An item of Inventory in Location works: the cell is open and not disabled. */
	TYPICALSHOOTER_API bool IsWorking(const UInventoryComponent& Inventory, const FHhAxialCoord& Location);
}
