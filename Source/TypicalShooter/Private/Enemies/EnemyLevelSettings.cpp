#include "Enemies/EnemyLevelSettings.h"

#include "Difficulty/DifficultyLevelSettings.h"
#include "Shooting/AttackTypes.h"

namespace EnemyLevelSettingsImpl
{
	float Eval(const FRuntimeFloatCurve& Curve, const int32 Level)
	{
		const FRichCurve* Rich = Curve.GetRichCurveConst();
		return Rich && Rich->GetNumKeys() > 0 ? Rich->Eval(static_cast<float>(DifficultyLevel::Clamp(Level))) : 1.f;
	}
}

float UEnemyLevelSettings::GetHealthMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsImpl::Eval(HealthMultiplier, Level);
}

float UEnemyLevelSettings::GetDamageMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsImpl::Eval(DamageMultiplier, Level);
}

float UEnemyLevelSettings::GetSpreadMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsImpl::Eval(SpreadMultiplier, Level);
}

float UEnemyLevelSettings::GetBurstIntervalMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsImpl::Eval(BurstIntervalMultiplier, Level);
}

float UEnemyLevelSettings::GetMoveSpeedMultiplier(const int32 Level) const
{
	return EnemyLevelSettingsImpl::Eval(MoveSpeedMultiplier, Level);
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
	return Curve && Curve->GetNumKeys() > 0 ? FMath::Max(0, FMath::RoundToInt(Curve->Eval(static_cast<float>(DifficultyLevel::Clamp(Level))))) : 0;
}
