// Combat HUD, heat bars (MVP, ItemUpgrades R40): the heat of the slots with a weapon and of the shield. Implemented by
// USlotHeatStatusComponent.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SlotHeat_Model.generated.h"

/** Heat of one slot as of now, in shares of its limit. */
struct FHudSlotHeat
{
	FText Name;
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
	/** Slots with something that heats: the weapons left to right, then the shield. */
	virtual TArray<FHudSlotHeat> GetHudSlotHeats() const = 0;
	/** Fires when they change other than by the passing of time (server and clients). */
	virtual FHudSlotHeatChangedDelegate& GetHudSlotHeatChangedDelegate() = 0;
};
