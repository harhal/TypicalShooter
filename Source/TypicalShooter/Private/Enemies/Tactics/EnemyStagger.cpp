#include "Enemies/Tactics/EnemyStagger.h"

bool FEnemyStaggerMeter::AddDamage(const float Damage, const float MaxHealth, const double Now, const FEnemyStaggerSettings& Settings)
{
	if (!Settings.bEnabled || Damage <= 0.f || MaxHealth <= 0.f || IsStaggered(Now))
	{
		return false;
	}
	Hits.RemoveAll([Now, &Settings](const FHit& Hit) { return Now - Hit.Time > Settings.Window; });
	Hits.Add({Now, Damage});
	if (Now < CooldownEnd)
	{
		return false;
	}
	float Sum = 0.f;
	for (const FHit& Hit : Hits)
	{
		Sum += Hit.Damage;
	}
	if (Sum < Settings.Threshold * MaxHealth)
	{
		return false;
	}
	Hits.Reset();
	StaggerEnd = Now + Settings.Duration;
	CooldownEnd = StaggerEnd + Settings.Cooldown;
	return true;
}
