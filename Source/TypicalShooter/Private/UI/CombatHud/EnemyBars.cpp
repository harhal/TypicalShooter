#include "UI/CombatHud/EnemyBars.h"

#include "UI/CombatHud/EnemyBarsLook.h"
#include "UI/CombatHud/Health_Model.h"

namespace EnemyBarsPrivate
{
	/** From 1 down to 0 within Duration from Start on. */
	float FadeFrom(const double Start, const float Duration, const double Now)
	{
		if (Now <= Start)
		{
			return 1.f;
		}
		return Duration > 0.f ? FMath::Max(0.f, 1.f - static_cast<float>((Now - Start) / Duration)) : 0.f;
	}
}

void FEnemyBars::SetHealth(const FHudHealth& Health, const double Now, const FEnemyBarsLook& Look)
{
	const float Share = Health.Max > 0.f ? FMath::Clamp(Health.Health / Health.Max, 0.f, 1.f) : 0.f;
	if (MaxHealth == Health.Max && Share < HealthShare)
	{
		TrailShare = GetTrail(Now, Look);
		TrailTime = Now;
		HurtTime = Now;
	}
	HealthShare = Share;
	MaxHealth = Health.Max;
}

float FEnemyBars::GetOpacity(const double Now, const FEnemyBarsLook& Look) const
{
	const double LastSeen = FMath::Max3(HurtTime + Look.ShownTime, Stun.TouchTime + Look.ShownTime, Stun.GuardEnd);
	return HealthShare > 0.f ? EnemyBarsPrivate::FadeFrom(LastSeen, Look.FadeTime, Now) : 0.f;
}

float FEnemyBars::GetTrail(const double Now, const FEnemyBarsLook& Look) const
{
	const float Left = EnemyBarsPrivate::FadeFrom(TrailTime + Look.TrailHoldTime, Look.TrailCatchUpTime, Now);
	return HealthShare + FMath::Max(0.f, TrailShare - HealthShare) * Left;
}
