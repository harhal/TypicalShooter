// The heat of the slots as triggers of an item's ability (ItemUpgrades R20a, R42, R52): listens to the heat component of the owner and
// passes on what happened to which slot. Server only.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class USlotHeatComponent;

class FSlotHeatTriggers
{
public:
	DECLARE_DELEGATE_ThreeParams(FHandler, int32 /*Slot*/, const FGameplayTag& /*Kind*/, float /*Amount*/);

	/** Overheats, and with bJams also slots that jam and get cold after it. Null = nothing to listen to. */
	void Listen(USlotHeatComponent* Heat, bool bJams, const FHandler& Handler);
	void Stop();

private:
	TWeakObjectPtr<USlotHeatComponent> Source;
	FDelegateHandle OverheatHandle;
	FDelegateHandle JamHandle;
};
