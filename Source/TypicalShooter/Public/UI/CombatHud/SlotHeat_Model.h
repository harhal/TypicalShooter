// Combat HUD, heat bars (MVP, ItemUpgrades R40): the heat and the readiness of the slots. Implemented by
// USlotHeatStatusComponent.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SlotHeat_Model.generated.h"

/** Heat of one slot as of now, in shares of its limit. */
struct FHudSlotHeat
{
	FText Name;
	/** State to show while it is not jammed. */
	FText Status;
	/** It can't work, whatever the heat is: a weapon without enough power (R48), nothing to absorb. */
	bool bUnable = false;
	/** False: it is paid for with something else, there is no bar. */
	bool bHeats = true;
	float Fraction = 0.f;
	/** Lost per second until the next change. */
	float CoolingRate = 0.f;
	/** The weapon in hand. */
	bool bActive = false;
	/** Until the heat is gone. */
	bool bJammed = false;
	/** The window of the overheat (R20a): opens at From, closes at To. Equal: there is none to hit now. */
	float WindowFrom = 0.f;
	float WindowTo = 0.f;

	float GetFraction(const float Elapsed) const { return FMath::Clamp(Fraction - CoolingRate * FMath::Max(Elapsed, 0.f), 0.f, 1.f); }
	bool IsJammed(const float Elapsed) const { return bJammed && GetFraction(Elapsed) > 0.f; }
	bool HasWindow(const float Elapsed) const { return WindowFrom > WindowTo && GetFraction(Elapsed) >= WindowTo; }
	bool IsWindowOpen(const float Elapsed) const { return HasWindow(Elapsed) && GetFraction(Elapsed) <= WindowFrom; }
};

DECLARE_MULTICAST_DELEGATE(FHudSlotHeatChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USlotHeat_Model : public UInterface
{
	GENERATED_BODY()
};

class ISlotHeat_Model
{
	GENERATED_BODY()
public:
	/** Slots where something works: the weapons left to right, then the ones of UCombatHudSettings::SlotRows. */
	virtual TArray<FHudSlotHeat> GetHudSlotHeats() const = 0;
	/** Fires when they change other than by the passing of time (server and clients). */
	virtual FHudSlotHeatChangedDelegate& GetHudSlotHeatChangedDelegate() = 0;
};
