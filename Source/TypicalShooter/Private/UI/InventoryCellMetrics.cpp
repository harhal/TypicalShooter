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
	Font.TypefaceFontName = TEXT("Bold"); // the regular pixel face falls apart into rows when enlarged
	Font.Size = FMath::Max(InventoryCellMetrics::MinFontSize, FMath::RoundToFloat(Font.Size * HexSize / InventoryCellMetrics::FontHexSize));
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
