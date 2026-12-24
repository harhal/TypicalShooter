#include "Enemies/WeakSpots/EnemyWeakSpots.h"

#include "Enemies/WeakSpots/EnemyWeakSpotSettings.h"

float EnemyWeakSpots::DefaultMultiplier(const EEnemyWeakSpotKind Kind)
{
	const float* Multiplier = GetDefault<UEnemyWeakSpotSettings>()->Multipliers.Find(Kind);
	return Multiplier ? *Multiplier : 1.f;
}

FShotDamage EnemyWeakSpots::ScaleForZone(const FShotDamage& Damage, const float Multiplier)
{
	FShotDamage Scaled = Damage;
	Scaled.Scale(Multiplier);
	return Scaled;
}

TOptional<FEnemyHitPart> EnemyWeakSpots::PickHit(const TConstArrayView<FEnemyHitPart> Parts)
{
	TOptional<FEnemyHitPart> Best;
	for (const FEnemyHitPart& Part : Parts)
	{
		const bool bZone = Part.Zone != INDEX_NONE;
		const bool bBestZone = Best.IsSet() && Best->Zone != INDEX_NONE;
		if (!Best.IsSet() || (bZone && (!bBestZone || Part.Multiplier > Best->Multiplier)))
		{
			Best = Part;
		}
	}
	return Best;
}
