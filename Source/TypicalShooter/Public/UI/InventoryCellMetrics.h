// Sizes of what is drawn inside an inventory cell, all relative to its hex size (InventoryUI R-S3).

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

struct FHhAxialCoord;

struct TYPICALSHOOTER_API FInventoryCellMetrics
{
	/** HexSize = centre to corner. */
	explicit FInventoryCellMetrics(float InHexSize);

	/** Centre of a cell of a grid that is centred in LocalSize. */
	FVector2D GetCellCenter(const FHhAxialCoord& Location, const FVector2D& LocalSize) const;

	/** Side of the square item icon. */
	float GetIconSize() const;

	/** Font of the labels: grows with the cell, readable in the smallest one. */
	FSlateFontInfo GetLabelFont() const;

	/** Thickness of frames, whole pixels. */
	float GetLineThickness() const;

private:
	float HexSize;
};
