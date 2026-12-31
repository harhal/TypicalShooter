#include "ItemBuild/CellOutage.h"

#include "HhGridFunctions.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "Math/RandomStream.h"

namespace CellOutagePrivate
{
	/** Cells of a grid of GridRadius that Test takes, in spiral order. */
	TArray<FHhAxialCoord> Filter(const int32 GridRadius, const TFunctionRef<bool(const FHhAxialCoord&)> Test)
	{
		TArray<FHhAxialCoord> Found;
		const int32 NumCells = UHhGridFunctions::GetHexSpiralLength(GridRadius);
		for (int32 N = 0; N < NumCells; ++N)
		{
			const FHhAxialCoord Cell = UHhGridFunctions::MakeHexAxialCoordFromSpiral(N);
			if (Test(Cell))
			{
				Found.Add(Cell);
			}
		}
		return Found;
	}
}

TArray<FHhAxialCoord> CellOutage::PickSpot(const int32 GridRadius, const int32 SpotRadius, const FRandomStream& Stream)
{
	const FHhAxialCoord Centre = UHhGridFunctions::MakeHexAxialCoordFromSpiral(Stream.RandHelper(UHhGridFunctions::GetHexSpiralLength(GridRadius)));
	return CellOutagePrivate::Filter(GridRadius, [&](const FHhAxialCoord& Cell) { return UHhGridFunctions::GetHexDistance(Cell, Centre) <= SpotRadius; });
}

TArray<FHhAxialCoord> CellOutage::GetProtected(const UInventoryComponent& Inventory, const TConstArrayView<FPlacedItem> Items)
{
	TArray<TPair<FHhAxialCoord, int32>> Fuses;
	for (const FPlacedItem& Placed : Items)
	{
		const FInventoryItemManifest* Manifest = Placed.Key ? Placed.Key->GetItemManifest() : nullptr;
		const FFuse_ItemFragment* Fuse = Manifest ? Manifest->GetFragmentOfType<FFuse_ItemFragment>() : nullptr;
		if (Fuse && Inventory.IsLocationInBounds(Placed.Value))
		{
			Fuses.Emplace(Placed.Value, Fuse->Radius);
		}
	}
	return Fuses.IsEmpty() ? TArray<FHhAxialCoord>() : CellOutagePrivate::Filter(Inventory.GetGridRadius(), [&Fuses](const FHhAxialCoord& Cell)
	{
		return Fuses.ContainsByPredicate([&Cell](const TPair<FHhAxialCoord, int32>& Fuse) { return UHhGridFunctions::GetHexDistance(Cell, Fuse.Key) <= Fuse.Value; });
	});
}

TArray<FHhAxialCoord> CellOutage::GetDisabled(const UInventoryComponent& Inventory, const TConstArrayView<FPlacedItem> Items)
{
	TArray<FHhAxialCoord> Disabled = Inventory.GetDisabledCells();
	if (!Disabled.IsEmpty())
	{
		const TArray<FHhAxialCoord> Protected = GetProtected(Inventory, Items);
		Disabled.RemoveAll([&Protected](const FHhAxialCoord& Cell) { return Protected.Contains(Cell); });
	}
	return Disabled;
}

bool CellOutage::IsWorking(const UInventoryComponent& Inventory, const FHhAxialCoord& Location)
{
	return Inventory.IsLocationInBounds(Location) && !GetDisabled(Inventory, Inventory.GetPlacedItems()).Contains(Location);
}
