// The heat of one weapon slot (ItemUpgrades R17-R19, R21) as a function of time: it changes in jumps (a shot, another cooling
// rate) and falls evenly between them, so nothing ticks and only the jumps are replicated.

#pragma once

#include "CoreMinimal.h"
#include "WeaponHeat.generated.h"

USTRUCT()
struct TYPICALSHOOTER_API FWeaponHeat
{
	GENERATED_BODY()

	float GetHeat(double Now) const;
	/** Reached the limit and has not cooled down to 0 since. */
	bool IsJammed(double Now) const { return bJammed && GetHeat(Now) > 0.f; }

	/** Heat lost per second from Now on. */
	void SetCooling(double Now, float InCooling);
	/** Jams at Limit; the heat never goes above it. Amount = 0 only applies the limit. */
	void Add(double Now, float Amount, float Limit);

	float GetCooling() const { return Cooling; }

private:
	/** Counts the state anew from Now. */
	void Rebase(double Now);

	/** At Time. */
	UPROPERTY()
	float Heat = 0.f;

	/** Server world time. */
	UPROPERTY()
	double Time = 0.0;

	UPROPERTY()
	float Cooling = 0.f;

	UPROPERTY()
	bool bJammed = false;
};
