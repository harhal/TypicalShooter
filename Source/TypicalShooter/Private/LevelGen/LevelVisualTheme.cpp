#include "LevelGen/LevelVisualTheme.h"

const FName FLevelVisualTheme::BaseParameter(TEXT("Theme.Base"));
const FName FLevelVisualTheme::AccentParameter(TEXT("Theme.Accent"));
const FName FLevelVisualTheme::EmissiveParameter(TEXT("Theme.Emissive"));

const TSoftObjectPtr<UMaterialInterface>& FLevelVisualTheme::GetMaterial(const ELevelRoomPieceKind Kind) const
{
	switch (Kind)
	{
	case ELevelRoomPieceKind::Floor:
	case ELevelRoomPieceKind::Grate: return FloorMaterial;
	case ELevelRoomPieceKind::Ramp: return RampMaterial;
	case ELevelRoomPieceKind::Doorway: return DoorwayMaterial;
	case ELevelRoomPieceKind::Stripe: return StripeMaterial;
	default: return WallMaterial;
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
	BlendColor(Result.bBaseColor, Result.BaseColor, Style.bBaseColor, Style.BaseColor, Weight);
	BlendColor(Result.bAccentColor, Result.AccentColor, Style.bAccentColor, Style.AccentColor, Weight);
	BlendColor(Result.bEmissiveColor, Result.EmissiveColor, Style.bEmissiveColor, Style.EmissiveColor, Weight);
	BlendColor(Result.bLightTint, Result.LightTint, Style.bLightTint, Style.LightTint, Weight);
	return Result;
}
