#include "LevelGen/LevelThemeColors.h"

#include "Materials/MaterialInstanceDynamic.h"

const FName FLevelThemeColors::BaseParameter(TEXT("Theme.Base"));
const FName FLevelThemeColors::KeepMaterialTag(TEXT("LevelTheme.Keep"));
const FName FLevelThemeColors::AccentParameter(TEXT("Theme.Accent"));
const FName FLevelThemeColors::EmissiveParameter(TEXT("Theme.Emissive"));

void FLevelThemeColors::ApplyTo(UMaterialInstanceDynamic& Instance) const
{
	if (bBaseColor)
	{
		Instance.SetVectorParameterValue(BaseParameter, BaseColor);
	}
	if (bAccentColor)
	{
		Instance.SetVectorParameterValue(AccentParameter, AccentColor);
	}
	if (bEmissiveColor)
	{
		Instance.SetVectorParameterValue(EmissiveParameter, EmissiveColor);
	}
}
