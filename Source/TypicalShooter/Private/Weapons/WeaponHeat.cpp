#include "Weapons/WeaponHeat.h"

float FWeaponHeat::GetHeat(const double Now) const
{
	// A client's server time lags at first: before Time nothing has cooled yet.
	const float Elapsed = static_cast<float>(FMath::Max(Now - Time, 0.0));
	return FMath::Max(Heat - Cooling * Elapsed, 0.f);
}

void FWeaponHeat::SetCooling(const double Now, const float InCooling)
{
	Rebase(Now);
	Cooling = InCooling;
}

void FWeaponHeat::Add(const double Now, const float Amount, const float Limit)
{
	Rebase(Now);
	Heat += Amount;
	if (Heat >= Limit)
	{
		Heat = Limit;
		bJammed = true;
	}
}

void FWeaponHeat::Rebase(const double Now)
{
	bJammed = IsJammed(Now);
	Heat = GetHeat(Now);
	Time = Now;
}
