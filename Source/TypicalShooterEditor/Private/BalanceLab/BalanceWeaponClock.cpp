#include "BalanceLab/BalanceWeaponClock.h"

#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"

FBalanceWeaponClock::FBalanceWeaponClock(const FBalanceWeapon& Weapon)
	: ShotsPerBurst(FMath::Max(Weapon.Stats.ShotsPerBurst, 1))
	, ShotInterval(FMath::Max(Weapon.Stats.ShotInterval, 0.f))
	, BurstInterval(FMath::Max(Weapon.Stats.BurstInterval, UBalanceLabSettings::Get().GetFrameTime()))
	, ShotsToJam(Weapon.ShotsToJam)
	, JamTime(FMath::Max(Weapon.JamTime, 0.f))
	, ShotsLeftInBurst(ShotsPerBurst)
{
}

float FBalanceWeaponClock::Fire()
{
	const float Time = NextShotTime;
	++ShotsSinceJam;
	--ShotsLeftInBurst;
	const bool bBurstOver = ShotsLeftInBurst <= 0;
	NextShotTime += bBurstOver ? BurstInterval : ShotInterval;
	if (bBurstOver)
	{
		ShotsLeftInBurst = ShotsPerBurst;
	}
	if (ShotsToJam > 0 && ShotsSinceJam >= ShotsToJam)
	{
		Jam(Time); // starts with the last shot
	}
	return Time;
}

void FBalanceWeaponClock::Jam(const float Time)
{
	ShotsSinceJam = 0;
	// A jam longer than the pause cuts the burst: a new one starts after it.
	if (Time + JamTime > NextShotTime)
	{
		NextShotTime = Time + JamTime;
		ShotsLeftInBurst = ShotsPerBurst;
	}
}
