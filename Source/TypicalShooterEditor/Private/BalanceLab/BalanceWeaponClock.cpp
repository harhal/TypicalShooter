#include "BalanceLab/BalanceWeaponClock.h"

#include "BalanceLab/BalanceSetup.h"

namespace BalanceWeaponClockPrivate
{
	/** A zero pause between bursts lasts until the next frame (UAttackGameplayAbility::SetTimer). */
	constexpr float MinBurstInterval = 1.f / 60.f;
}

FBalanceWeaponClock::FBalanceWeaponClock(const FBalanceWeapon& Weapon)
	: ShotsPerBurst(FMath::Max(Weapon.Stats.ShotsPerBurst, 1))
	, ShotInterval(FMath::Max(Weapon.Stats.ShotInterval, 0.f))
	, BurstInterval(FMath::Max(Weapon.Stats.BurstInterval, BalanceWeaponClockPrivate::MinBurstInterval))
	, MagazineSize(FMath::Max(Weapon.MagazineSize, 1))
	, ReloadTime(FMath::Max(Weapon.ReloadTime, 0.f))
	, ShotsLeftInBurst(ShotsPerBurst)
	, Rounds(MagazineSize)
{
}

float FBalanceWeaponClock::Fire()
{
	const float Time = NextShotTime;
	--Rounds;
	--ShotsLeftInBurst;
	const bool bBurstOver = ShotsLeftInBurst <= 0;
	NextShotTime += bBurstOver ? BurstInterval : ShotInterval;
	if (bBurstOver)
	{
		ShotsLeftInBurst = ShotsPerBurst;
	}
	if (Rounds <= 0)
	{
		// The reload starts with the last shot; one longer than the pause cuts the burst: a new one starts after it.
		Rounds = MagazineSize;
		if (Time + ReloadTime > NextShotTime)
		{
			NextShotTime = Time + ReloadTime;
			ShotsLeftInBurst = ShotsPerBurst;
		}
	}
	return Time;
}
