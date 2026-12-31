#include "UI/Style/HudColors.h"

#include "UI/InventoryUISettings.h"
#include "UI/Style/HudStyle.h"

FLinearColor HudColors::ForHealth(const float Health, const float Max)
{
	if (Max <= 0.f)
	{
		return HudStyle::Color(EHudColor::TextDim);
	}
	const bool bLow = Health <= Max * HudStyle::Get().LowHealthFraction;
	return HudStyle::Color(bLow ? EHudColor::Danger : EHudColor::Player);
}

FHudGridColors HudColors::ForGrid()
{
	const UInventoryUISettings& Settings = UInventoryUISettings::Get();
	FHudGridColors Colors;
	Colors.Cell = HudStyle::Color(EHudColor::Frame);
	Colors.Open = HudStyle::Color(EHudColor::Frame).CopyWithNewOpacity(Settings.OpenOpacity);
	Colors.Hovered = HudStyle::Color(EHudColor::Text).CopyWithNewOpacity(Settings.HoveredOpacity);
	Colors.Selected = HudStyle::Color(EHudColor::Interactive).CopyWithNewOpacity(Settings.SelectedOpacity);
	Colors.DropTarget = HudStyle::Color(EHudColor::Interactive).CopyWithNewOpacity(Settings.DropTargetOpacity);
	Colors.Cursor = HudStyle::Color(EHudColor::Player).CopyWithNewOpacity(Settings.CursorOpacity);
	Colors.Fits = HudStyle::Color(EHudColor::Interactive).CopyWithNewOpacity(Settings.FitsOpacity);
	return Colors;
}

FLinearColor HudColors::ForPowerStep(const bool bReached)
{
	return HudStyle::Color(bReached ? EHudColor::Player : EHudColor::TextDim);
}

FLinearColor HudColors::ForCurse()
{
	return HudStyle::Color(EHudColor::Danger);
}

FLinearColor HudColors::ForInteractionRow(const bool bSelected)
{
	return HudStyle::Color(bSelected ? EHudColor::Interactive : EHudColor::Text);
}

FLinearColor HudColors::ForSlotHeat(const bool bJammed)
{
	return HudStyle::Color(bJammed ? EHudColor::Danger : EHudColor::Player);
}

FLinearColor HudColors::ForOverheatMark(const bool bOpen)
{
	return HudStyle::Color(bOpen ? EHudColor::Text : EHudColor::Interactive);
}
