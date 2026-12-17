// Sizes of what is drawn inside an inventory cell, all relative to its hex size (InventoryUI R-S3).

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

struct TYPICALSHOOTER_API FInventoryCellMetrics
{
	/** HexSize = centre to corner. */
	explicit FInventoryCellMetrics(float InHexSize);

	/** Side of the square item icon; smaller on the power grid, where the face spokes stay visible around it. */
	float GetIconSize(bool bOnPowerGrid) const;

	/** Font of the power / slot labels: grows with the cell, readable in the smallest one. */
	FSlateFontInfo GetLabelFont() const;

	/** Distance of the label centres from the cell centre: slot mark above the icon, power below it. */
	float GetLabelOffset() const;

	/** Thickness of frames and power traces, whole pixels. */
	float GetLineThickness() const;
	float GetPadSize() const { return 2.f * GetLineThickness(); }

private:
	float HexSize;
};
