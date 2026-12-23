#include "UI/InventoryCellMetrics.h"

#include "UI/InventoryUISettings.h"
#include "UI/Style/HudStyle.h"

FInventoryCellMetrics::FInventoryCellMetrics(const float InHexSize)
	: HexSize(InHexSize)
{
}

float FInventoryCellMetrics::GetIconSize(const bool bOnPowerGrid) const
{
	return HexSize * (bOnPowerGrid ? UInventoryUISettings::Get().PowerIconSize : UInventoryUISettings::Get().IconSize);
}

FSlateFontInfo FInventoryCellMetrics::GetLabelFont() const
{
	FSlateFontInfo Font = HudStyle::Font(EHudFont::Tiny);
	// Half steps of the font's pixel grid: whole ones are too coarse for small cells. Rounded down, so that
	// a label does not reach into the next cell.
	const float Step = 0.5f * HudStyle::Get().FontGridSize;
	const float Smallest = FMath::CeilToFloat(UInventoryUISettings::Get().MinLabelFontSize / Step);
	const float Steps = FMath::FloorToFloat(Font.Size * HexSize / UInventoryUISettings::Get().LabelFontHexSize / Step + UE_KINDA_SMALL_NUMBER);
	Font.Size = FMath::Max(Smallest, Steps) * Step;
	return Font;
}

float FInventoryCellMetrics::GetLabelOffset() const
{
	return HexSize * UInventoryUISettings::Get().LabelOffset;
}

float FInventoryCellMetrics::GetLineThickness() const
{
	return FMath::Max(1.f, FMath::RoundToFloat(HexSize * UInventoryUISettings::Get().LineThickness));
}
