#include "UI/Style/HudStyle.h"

#include "Brushes/SlateColorBrush.h"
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

namespace HudStyleImpl
{
	FSlateFontInfo MakeFont(const UHudStyleSettings& Settings, const FHudFontRole& FontRole)
	{
		if (const UObject* Family = Settings.FontFamily.TryLoad(); Family && Family->IsA<UFont>())
		{
			return FSlateFontInfo(Family, FontRole.Size, FontRole.Typeface);
		}
		return FCoreStyle::GetDefaultFontStyle(FontRole.Typeface, FontRole.Size);
	}
}

FSlateFontInfo HudStyle::Font(const EHudFont Role)
{
	const UHudStyleSettings& Settings = Get();
	FSlateFontInfo Font = HudStyleImpl::MakeFont(Settings, Settings.GetFontRole(Role));
	// Small text gets a dark outline so it reads over the power traces and the scene (U1).
	if (Role == EHudFont::Tiny || Role == EHudFont::Small)
	{
		Font.OutlineSettings.OutlineSize = 1;
		Font.OutlineSettings.OutlineColor = Settings.SmallTextOutline;
	}
	return Font;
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

float HudStyle::Space(const EHudSpace Space)
{
	return Get().Spaces.FindRef(Space);
}

const FSlateBrush* HudStyle::WhiteBrush()
{
	static const FSlateColorBrush Brush(FLinearColor::White);
	return &Brush;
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

FButtonStyle HudStyle::ButtonStyle(const EHudColor Normal)
{
	FButtonStyle Style;
	Style.SetNormal(FrameBrush(Normal));
	Style.SetHovered(FrameBrush(EHudColor::Interactive));
	Style.SetPressed(FrameBrush(EHudColor::Interactive));
	Style.SetDisabled(FrameBrush(EHudColor::TextDim));
	Style.SetNormalPadding(FramePadding());
	Style.SetPressedPadding(FramePadding());
	return Style;
}
