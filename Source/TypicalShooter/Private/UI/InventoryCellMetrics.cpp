#include "UI/InventoryCellMetrics.h"

#include "UI/Style/HudStyle.h"

namespace InventoryCellMetrics
{
	constexpr float IconSize = 1.25f;
	constexpr float PowerIconSize = 1.05f;
	constexpr float LabelOffset = 0.7f;
	constexpr float LineThickness = 0.04f;
	/** Hex size the HUD style's Tiny font was chosen for. */
	constexpr float FontHexSize = 50.f;
	constexpr float MinFontSize = 10.f;
}

FInventoryCellMetrics::FInventoryCellMetrics(const float InHexSize)
	: HexSize(InHexSize)
{
}

float FInventoryCellMetrics::GetIconSize(const bool bOnPowerGrid) const
{
	return HexSize * (bOnPowerGrid ? InventoryCellMetrics::PowerIconSize : InventoryCellMetrics::IconSize);
}

FSlateFontInfo FInventoryCellMetrics::GetLabelFont() const
{
	FSlateFontInfo Font = HudStyle::Font(EHudFont::Tiny);
	// Half steps of the font's pixel grid: whole ones are too coarse for small cells. Rounded down, so that
	// a label does not reach into the next cell.
	const float Step = 0.5f * HudStyle::Get().FontGridSize;
	const float Smallest = FMath::CeilToFloat(InventoryCellMetrics::MinFontSize / Step);
	const float Steps = FMath::FloorToFloat(Font.Size * HexSize / InventoryCellMetrics::FontHexSize / Step + UE_KINDA_SMALL_NUMBER);
	Font.Size = FMath::Max(Smallest, Steps) * Step;
	return Font;
}

float FInventoryCellMetrics::GetLabelOffset() const
{
	return HexSize * InventoryCellMetrics::LabelOffset;
}

float FInventoryCellMetrics::GetLineThickness() const
{
	return FMath::Max(1.f, FMath::RoundToFloat(HexSize * InventoryCellMetrics::LineThickness));
}
