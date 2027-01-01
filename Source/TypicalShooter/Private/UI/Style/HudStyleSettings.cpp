#include "UI/Style/HudStyleSettings.h"

FLinearColor UHudStyleSettings::GetColor(const EHudColor Color) const
{
	switch (Color)
	{
	case EHudColor::Panel: return Panel;
	case EHudColor::Frame: return Frame;
	case EHudColor::Text: return Text;
	case EHudColor::TextDim: return TextDim;
	case EHudColor::Player: return Player;
	case EHudColor::Interactive: return Interactive;
	case EHudColor::Danger: return Danger;
	case EHudColor::Hell: return Hell;
	case EHudColor::Stunned: return Stunned;
	}
	return Text;
}

const FHudFontRole& UHudStyleSettings::GetFontRole(const EHudFont Role) const
{
	switch (Role)
	{
	case EHudFont::Tiny: return Tiny;
	case EHudFont::Small: return Small;
	case EHudFont::Body: return Body;
	case EHudFont::Heading: return Heading;
	case EHudFont::Counter: return Counter;
	}
	return Body;
}
