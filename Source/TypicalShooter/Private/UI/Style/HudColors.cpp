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

FLinearColor HudColors::ForReceiverSlot(const EReceiverSlotState State)
{
	switch (State)
	{
	case EReceiverSlotState::Ready: return HudStyle::Color(EHudColor::Player);
	case EReceiverSlotState::Cooldown: return HudStyle::Color(EHudColor::Danger);
	case EReceiverSlotState::NoPower: return HudStyle::Color(EHudColor::Danger);
	case EReceiverSlotState::Active: return HudStyle::Color(EHudColor::Text);
	default: return HudStyle::Color(EHudColor::TextDim);
	}
}

FLinearColor HudColors::ForReceiverSlot(const FReceiverSlotStatus& Status)
{
	const bool bEmptyMagazine = Status.Magazine > 0 && Status.Rounds <= 0;
	return bEmptyMagazine ? HudStyle::Color(EHudColor::Danger) : ForReceiverSlot(Status.State);
}

FLinearColor HudColors::ForSlotHeat(const bool bJammed)
{
	return HudStyle::Color(bJammed ? EHudColor::Danger : EHudColor::Player);
}

FLinearColor HudColors::ForOverheatMark(const bool bOpen)
{
	return HudStyle::Color(bOpen ? EHudColor::Text : EHudColor::Interactive);
}

FLinearColor HudColors::ForPowerSource(const EPowerSourceState State)
{
	switch (State)
	{
	case EPowerSourceState::Ready: return HudStyle::Color(EHudColor::Player);
	case EPowerSourceState::Refilling: return HudStyle::Color(EHudColor::Interactive);
	default: return HudStyle::Color(EHudColor::Danger);
	}
}
