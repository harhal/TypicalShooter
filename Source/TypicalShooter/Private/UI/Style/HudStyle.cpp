#include "UI/Style/HudStyle.h"

#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

const UHudStyleSettings& HudStyle::Get()
{
	return *GetDefault<UHudStyleSettings>();
}

FLinearColor HudStyle::Color(const EHudColor Color)
{
	return Get().GetColor(Color);
}

FSlateFontInfo HudStyle::Font(const EHudFont Role)
{
	const UHudStyleSettings& Settings = Get();
	const FHudFontRole& FontRole = Settings.GetFontRole(Role);
	if (const UObject* Family = Settings.FontFamily.TryLoad(); Family && Family->IsA<UFont>())
	{
		return FSlateFontInfo(Family, FontRole.Size, FontRole.Typeface);
	}
	const bool bBold = FontRole.Typeface == TEXT("Bold");
	return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", FontRole.Size);
}

FLinearColor HudStyle::FromHex(const TCHAR* Hex)
{
	return FLinearColor(FColor::FromHex(Hex));
}
