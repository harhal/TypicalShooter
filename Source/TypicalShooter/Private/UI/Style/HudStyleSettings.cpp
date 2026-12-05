#include "UI/Style/HudStyleSettings.h"

#include "UI/Style/HudStyle.h"

namespace HudStyleDefaults
{
	FHudFontRole Role(const int32 Size, const TCHAR* Typeface)
	{
		FHudFontRole Result;
		Result.Size = Size;
		Result.Typeface = Typeface;
		return Result;
	}
}

UHudStyleSettings::UHudStyleSettings()
{
	Panel = HudStyle::FromHex(TEXT("151925"));
	Frame = HudStyle::FromHex(TEXT("3A4256"));
	Text = HudStyle::FromHex(TEXT("E6E9EF"));
	TextDim = HudStyle::FromHex(TEXT("8A93A6"));
	Player = HudStyle::FromHex(TEXT("3EE8E0"));
	Interactive = HudStyle::FromHex(TEXT("FFC83D"));
	Danger = HudStyle::FromHex(TEXT("FF3B3B"));
	Hell = HudStyle::FromHex(TEXT("8E1B2E"));

	Tiny = HudStyleDefaults::Role(10, TEXT("Regular"));
	Small = HudStyleDefaults::Role(12, TEXT("Regular"));
	Body = HudStyleDefaults::Role(16, TEXT("Regular"));
	Heading = HudStyleDefaults::Role(20, TEXT("Bold"));
	Counter = HudStyleDefaults::Role(28, TEXT("Bold"));
}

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
