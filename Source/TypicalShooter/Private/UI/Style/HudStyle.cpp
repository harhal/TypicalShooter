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

FSlateBrush HudStyle::FrameBrush(const EHudColor Tint)
{
	const UHudStyleSettings& Settings = Get();
	FSlateBrush Brush;
	Brush.TintColor = FSlateColor(Color(Tint));
	Brush.DrawAs = ESlateBrushDrawType::Box;
	if (UObject* Texture = Settings.FrameTexture.TryLoad())
	{
		Brush.SetResourceObject(Texture);
		const float Side = static_cast<float>(Settings.FrameSize * Settings.FrameScale);
		Brush.ImageSize = FVector2D(Side, Side);
		Brush.Margin = FMargin(static_cast<float>(Settings.FrameSlice) / static_cast<float>(Settings.FrameSize));
	}
	return Brush;
}

FSlateBrush HudStyle::CellBrush()
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::Image;
	if (UObject* Texture = Get().CellTexture.TryLoad())
	{
		Brush.SetResourceObject(Texture);
	}
	return Brush;
}

FMargin HudStyle::FramePadding()
{
	const UHudStyleSettings& Settings = Get();
	return FMargin(static_cast<float>(Settings.FrameSlice * Settings.FrameScale));
}

FLinearColor HudStyle::FromHex(const TCHAR* Hex)
{
	return FLinearColor(FColor::FromHex(Hex));
}
