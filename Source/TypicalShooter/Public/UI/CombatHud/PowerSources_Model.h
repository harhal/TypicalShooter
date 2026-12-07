// Combat HUD, power sources (MVP, power sources R13): what a power sources model exposes to the HUD. Implemented by
// UPowerSourcesStatusComponent.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/PowerSourceStatus.h"
#include "UObject/Interface.h"
#include "PowerSources_Model.generated.h"

DECLARE_MULTICAST_DELEGATE(FHudPowerSourcesChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPowerSources_Model : public UInterface
{
	GENERATED_BODY()
};

class IPowerSources_Model
{
	GENERATED_BODY()
public:
	/** Every source with charges, in inventory placement order, as of now. */
	virtual TArray<FPowerSourceStatus> GetHudPowerSources() const = 0;
	/** Fires when a source's state changes other than by the passing of time (charges, refill start / end, a source in
	 *  or out); a refill's fill grows by FillRate in between. */
	virtual FHudPowerSourcesChangedDelegate& GetHudPowerSourcesChangedDelegate() = 0;
};
