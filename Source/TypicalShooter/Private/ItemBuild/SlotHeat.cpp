#include "ItemBuild/SlotHeat.h"

float FSlotHeat::GetHeat(const double Now) const
{
	// A client's server time lags at first: before Time nothing has cooled yet.
	const float Elapsed = static_cast<float>(FMath::Max(Now - Time, 0.0));
	return FMath::Max(Heat - Cooling * Elapsed, 0.f);
}

void FSlotHeat::SetCooling(const double Now, const float InCooling)
{
	Rebase(Now);
	Cooling = InCooling;
}

void FSlotHeat::Add(const double Now, const float Amount, const float Limit)
{
	Rebase(Now);
	Heat += Amount;
	if (Heat >= Limit)
	{
		Heat = Limit;
		bJammed = true;
	}
}

void FSlotHeat::Overheat(const double Now, const float Amount)
{
	Rebase(Now);
	Heat = FMath::Max(Heat - Amount, 0.f);
	bOverheated = true;
}

void FSlotHeat::Rebase(const double Now)
{
	bOverheated = IsOverheated(Now);
	bJammed = IsJammed(Now);
	Heat = GetHeat(Now);
	Time = Now;
}
