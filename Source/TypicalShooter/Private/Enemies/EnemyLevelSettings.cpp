#include "Enemies/EnemyLevelSettings.h"

#include "Shooting/AttackTypes.h"

namespace EnemyLevelSettingsDefaults
{
	/** Linear from x1 at level 1: health +4 % per level, damage +3 % per level; at level 100 spread x0.4, pause between
	 * bursts x0.5, walk speed x1.3. */
	constexpr float HealthAtMaxLevel = 4.96f;
	constexpr float DamageAtMaxLevel = 3.97f;
	constexpr float SpreadAtMaxLevel = 0.4f;
	constexpr float BurstIntervalAtMaxLevel = 0.5f;
	constexpr float MoveSpeedAtMaxLevel = 1.3f;
	/** Extra attack tokens: 0 at level 1, 2 at level 100 (1 from about level 26). */
	constexpr float TokenBonusAtMaxLevel = 2.f;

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
	EnemyLevelSettingsDefaults::MakeLinear(SpreadMultiplier, EnemyLevelSettingsDefaults::SpreadAtMaxLevel);
	EnemyLevelSettingsDefaults::MakeLinear(BurstIntervalMultiplier, EnemyLevelSettingsDefaults::BurstIntervalAtMaxLevel);
	EnemyLevelSettingsDefaults::MakeLinear(MoveSpeedMultiplier, EnemyLevelSettingsDefaults::MoveSpeedAtMaxLevel);
	FRichCurve* Bonus = TokenBonus.GetRichCurve();
	Bonus->SetKeyInterpMode(Bonus->AddKey(MinLevel, 0.f), RCIM_Linear);
	Bonus->SetKeyInterpMode(Bonus->AddKey(MaxLevel, EnemyLevelSettingsDefaults::TokenBonusAtMaxLevel), RCIM_Linear);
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

float UEnemyLevelSettings::GetSpreadMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsDefaults::Eval(SpreadMultiplier, Level);
}

float UEnemyLevelSettings::GetBurstIntervalMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsDefaults::Eval(BurstIntervalMultiplier, Level);
}

float UEnemyLevelSettings::GetMoveSpeedMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsDefaults::Eval(MoveSpeedMultiplier, Level);
}

float UEnemyLevelSettings::GetAttackMultiplier(const EAttackAttribute Attribute, const int32 Level) const
{
	if (Attribute >= EAttackAttribute::DamagePhysical && Attribute < EAttackAttribute::Count)
	{
		return GetDamageMultiplier(Level);
	}
	switch (Attribute)
	{
	case EAttackAttribute::SpreadPerShot:
	case EAttackAttribute::SpreadMax:
		return GetSpreadMultiplier(Level);
	case EAttackAttribute::BurstInterval:
		return GetBurstIntervalMultiplier(Level);
	default:
		return 1.f;
	}
}

int32 UEnemyLevelSettings::GetTokenBonus(const int32 Level) const
{
	const FRichCurve* Curve = TokenBonus.GetRichCurveConst();
	return Curve && Curve->GetNumKeys() > 0 ? FMath::Max(0, FMath::RoundToInt(Curve->Eval(static_cast<float>(ClampLevel(Level))))) : 0;
}
