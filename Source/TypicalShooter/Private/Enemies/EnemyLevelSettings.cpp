#include "Enemies/EnemyLevelSettings.h"

namespace EnemyLevelSettingsDefaults
{
	/** Linear from x1 at level 1: health +4 % per level, damage +3 % per level. */
	constexpr float HealthAtMaxLevel = 4.96f;
	constexpr float DamageAtMaxLevel = 3.97f;

	void MakeLinear(FRuntimeFloatCurve& Curve, const float AtMaxLevel)
	{
		FRichCurve* Rich = Curve.GetRichCurve();
		Rich->SetKeyInterpMode(Rich->AddKey(UEnemyLevelSettings::MinLevel, 1.f), RCIM_Linear);
		Rich->SetKeyInterpMode(Rich->AddKey(UEnemyLevelSettings::MaxLevel, AtMaxLevel), RCIM_Linear);
	}

	float Eval(const FRuntimeFloatCurve& Curve, const int32 Level)
	{
		const FRichCurve* Rich = Curve.GetRichCurveConst();
		return Rich && Rich->GetNumKeys() > 0 ? Rich->Eval(static_cast<float>(UEnemyLevelSettings::ClampLevel(Level))) : 1.f;
	}
}

UEnemyLevelSettings::UEnemyLevelSettings()
{
	EnemyLevelSettingsDefaults::MakeLinear(HealthMultiplier, EnemyLevelSettingsDefaults::HealthAtMaxLevel);
	EnemyLevelSettingsDefaults::MakeLinear(DamageMultiplier, EnemyLevelSettingsDefaults::DamageAtMaxLevel);
}

int32 UEnemyLevelSettings::ClampLevel(const int32 Level)
{
	return FMath::Clamp(Level, MinLevel, MaxLevel);
}

float UEnemyLevelSettings::GetHealthMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsDefaults::Eval(HealthMultiplier, Level);
}

float UEnemyLevelSettings::GetDamageMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsDefaults::Eval(DamageMultiplier, Level);
}
