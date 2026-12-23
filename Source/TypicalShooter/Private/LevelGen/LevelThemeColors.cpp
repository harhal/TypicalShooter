#include "LevelGen/LevelThemeColors.h"

#include "LevelGen/LevelThemeSettings.h"
#include "Materials/MaterialInstanceDynamic.h"

void FLevelThemeColors::ApplyTo(UMaterialInstanceDynamic& Instance) const
{
	const ULevelThemeSettings& Names = ULevelThemeSettings::Get();
	if (bBaseColor)
	{
		Instance.SetVectorParameterValue(Names.BaseParameter, BaseColor);
	}
	if (bAccentColor)
	{
		Instance.SetVectorParameterValue(Names.AccentParameter, AccentColor);
	}
	if (bEmissiveColor)
	{
		Instance.SetVectorParameterValue(Names.EmissiveParameter, EmissiveColor);
	}
}
