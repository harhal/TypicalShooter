#include "Enemies/Tactics/EnemyThreat.h"

bool EnemyThreat::IsWounded(const float Health, const float MaxHealth, const float Fraction)
{
	return MaxHealth > 0.f && Health > 0.f && Health / MaxHealth < Fraction;
}

FEnemyDistanceBand EnemyThreat::RetreatBand(const FEnemyDistanceBand& Band, const float Share)
{
	const float Width = FMath::Max(0.f, Band.Max - Band.Min);
	return {Band.Max - FMath::Clamp(Share, 0.f, 1.f) * Width, Band.Max};
}
