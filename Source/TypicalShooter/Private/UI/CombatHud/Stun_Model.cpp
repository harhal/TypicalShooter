#include "UI/CombatHud/Stun_Model.h"

#include "UI/CombatHud/EnemyBarsLook.h"

float FHudStun::GetBuildup(const double Now) const
{
	return FMath::Clamp(Peak - Fade * static_cast<float>(Now - Time), 0.f, Peak);
}

float FHudStun::GetStunLeft(const double Now) const
{
	return IsStunned(Now) ? FMath::Clamp(static_cast<float>((StunEnd - Now) / (StunEnd - StunStart)), 0.f, 1.f) : 0.f;
}

bool FHudStun::IsLit(const double Now, const FEnemyBarsLook& Look) const
{
	const double Left = StunEnd - Now;
	return IsStunned(Now) && (Left > Look.BlinkTime || Look.BlinkStep <= 0.f || (FMath::FloorToInt32(Left / Look.BlinkStep) & 1) == 1);
}

bool FHudStun::IsGlinting(const double Now, const FEnemyBarsLook& Look) const
{
	return Now < ResistTime + Look.GlintTime;
}
