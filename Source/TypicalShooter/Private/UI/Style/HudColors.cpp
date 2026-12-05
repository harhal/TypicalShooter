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

FLinearColor HudColors::ForInteractionRow(const bool bSelected)
{
	return HudStyle::Color(bSelected ? EHudColor::Interactive : EHudColor::Text);
}
