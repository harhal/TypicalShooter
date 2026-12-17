#include "UI/Style/HudColors.h"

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
	FHudGridColors Colors;
	Colors.Cell = HudStyle::Color(EHudColor::Frame);
	Colors.Open = HudStyle::Color(EHudColor::Frame).CopyWithNewOpacity(0.35f);
	Colors.Hovered = HudStyle::Color(EHudColor::Text).CopyWithNewOpacity(0.15f);
	Colors.Selected = HudStyle::Color(EHudColor::Interactive).CopyWithNewOpacity(0.4f);
	Colors.DropTarget = HudStyle::Color(EHudColor::Interactive).CopyWithNewOpacity(0.7f);
	Colors.Cursor = HudStyle::Color(EHudColor::Player).CopyWithNewOpacity(0.5f);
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

FLinearColor HudColors::ForPowerSource(const EPowerSourceState State)
{
	switch (State)
	{
	case EPowerSourceState::Ready: return HudStyle::Color(EHudColor::Player);
	case EPowerSourceState::Refilling: return HudStyle::Color(EHudColor::Interactive);
	default: return HudStyle::Color(EHudColor::Danger);
	}
}
