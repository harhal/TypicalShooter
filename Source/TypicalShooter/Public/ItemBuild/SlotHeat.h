// The heat of one slot (ItemUpgrades R17-R19, R21) as a function of time: it changes in jumps (a shot, a stopped hit, another cooling
// rate) and falls evenly between them, so nothing ticks and only the jumps are replicated.

#pragma once

#include "CoreMinimal.h"
#include "SlotHeat.generated.h"

USTRUCT()
struct TYPICALSHOOTER_API FSlotHeat
{
	GENERATED_BODY()

	float GetHeat(double Now) const;
	/** Reached the limit and has not cooled down to 0 since. */
	bool IsJammed(double Now) const { return bJammed && GetHeat(Now) > 0.f; }

	/** Has had its overheat since it jammed (R20a). */
	bool IsOverheated(double Now) const { return bOverheated && IsJammed(Now); }
	/** Loses Amount at once and counts as overheated. */
	void Overheat(double Now, float Amount);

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

	UPROPERTY()
	bool bOverheated = false;
};
