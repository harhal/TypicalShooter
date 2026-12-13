#include "LevelGen/LevelVisualTheme.h"

const FName FLevelVisualTheme::BaseParameter(TEXT("Theme.Base"));
const FName FLevelVisualTheme::KeepMaterialTag(TEXT("LevelTheme.Keep"));
const FName FLevelVisualTheme::AccentParameter(TEXT("Theme.Accent"));
const FName FLevelVisualTheme::EmissiveParameter(TEXT("Theme.Emissive"));

const TSoftObjectPtr<UMaterialInterface>& FLevelVisualTheme::GetMaterial(const ELevelTileRole Role) const
{
	const auto Or = [](const TSoftObjectPtr<UMaterialInterface>& Own, const TSoftObjectPtr<UMaterialInterface>& Fallback)
		-> const TSoftObjectPtr<UMaterialInterface>& { return Own.IsNull() ? Fallback : Own; };
	switch (Role)
	{
	case ELevelTileRole::Floor: return FloorMaterial;
	case ELevelTileRole::Ramp: return RampMaterial;
	case ELevelTileRole::Wall: return WallMaterial;
	case ELevelTileRole::Doorway: return DoorwayMaterial;
	case ELevelTileRole::Stripe: return StripeMaterial;
	case ELevelTileRole::DoorStripe: return Or(DoorStripeMaterial, StripeMaterial);
	case ELevelTileRole::Chamfer: return Or(ChamferMaterial, WallMaterial);
	case ELevelTileRole::Railing: return Or(RailingMaterial, WallMaterial);
	case ELevelTileRole::Grate: return Or(GrateMaterial, FloorMaterial);
	case ELevelTileRole::WallNiche: return WallMaterial;
	case ELevelTileRole::Niche: return NicheMaterial;
	default:
	{
		// Decor and pillars keep their own materials (coloured by the theme's parameters).
		static const TSoftObjectPtr<UMaterialInterface> None;
		return None;
	}
	}
}

namespace LevelVisualThemePrivate
{
	void BlendMaterial(TSoftObjectPtr<UMaterialInterface>& Result, const TSoftObjectPtr<UMaterialInterface>& Style)
	{
		if (!Style.IsNull())
		{
			Result = Style;
		}
	}

	void BlendColor(bool& bResult, FLinearColor& Result, const bool bStyle, const FLinearColor& Style, const float Weight)
	{
		if (!bStyle)
		{
			return;
		}
		Result = bResult ? FLinearColor::LerpUsingHSV(Result, Style, Weight) : Style;
		bResult = true;
	}
}

FLevelVisualTheme LevelVisualTheme::Blend(const FLevelVisualTheme& Base, const FLevelVisualTheme& Style, const float StyleWeight)
{
	using namespace LevelVisualThemePrivate;
	const float Weight = FMath::Clamp(StyleWeight, 0.f, 1.f);
	FLevelVisualTheme Result = Base;
	BlendMaterial(Result.FloorMaterial, Style.FloorMaterial);
	BlendMaterial(Result.WallMaterial, Style.WallMaterial);
	BlendMaterial(Result.DoorwayMaterial, Style.DoorwayMaterial);
	BlendMaterial(Result.RampMaterial, Style.RampMaterial);
	BlendMaterial(Result.StripeMaterial, Style.StripeMaterial);
	BlendMaterial(Result.DoorStripeMaterial, Style.DoorStripeMaterial);
	BlendMaterial(Result.ChamferMaterial, Style.ChamferMaterial);
	BlendMaterial(Result.RailingMaterial, Style.RailingMaterial);
	BlendMaterial(Result.GrateMaterial, Style.GrateMaterial);
	BlendMaterial(Result.NicheMaterial, Style.NicheMaterial);
	BlendColor(Result.bBaseColor, Result.BaseColor, Style.bBaseColor, Style.BaseColor, Weight);
	BlendColor(Result.bAccentColor, Result.AccentColor, Style.bAccentColor, Style.AccentColor, Weight);
	BlendColor(Result.bEmissiveColor, Result.EmissiveColor, Style.bEmissiveColor, Style.EmissiveColor, Weight);
	BlendColor(Result.bLightTint, Result.LightTint, Style.bLightTint, Style.LightTint, Weight);
	return Result;
}
