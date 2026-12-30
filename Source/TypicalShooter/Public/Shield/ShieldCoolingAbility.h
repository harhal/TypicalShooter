// Active cooling of the shield (ItemUpgrades R20, R23): like the one of a weapon, on the shield's own button.

#pragma once

#include "CoreMinimal.h"
#include "ItemAbilities/SlotCoolingAbility.h"
#include "ShieldCoolingAbility.generated.h"

UCLASS()
class TYPICALSHOOTER_API UShieldCoolingAbility : public USlotCoolingAbility
{
	GENERATED_BODY()

protected:
	/** The shield slot while a shield works in it. */
	virtual int32 FindSlot(const AActor& Avatar) const override;
};
