// Combat HUD, ammo reserve counter (MVP): what an ammo reserve model exposes to the HUD. Implemented by
// UAmmoReserveComponent.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AmmoReserve_Model.generated.h"

/** Reserve of one ammo kind. */
struct FHudAmmoReserve
{
	/** Last part of the Ammo.* tag ("Bullet"). */
	FText Kind;
	int32 Amount = 0;
};

DECLARE_MULTICAST_DELEGATE(FHudAmmoReserveChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UAmmoReserve_Model : public UInterface
{
	GENERATED_BODY()
};

class IAmmoReserve_Model
{
	GENERATED_BODY()
public:
	/** Non-empty reserves in ShootingTags::GetAmmoTypes() order. */
	virtual TArray<FHudAmmoReserve> GetHudAmmoReserves() const = 0;
	/** Fires when any reserve changes (server and clients). */
	virtual FHudAmmoReserveChangedDelegate& GetHudAmmoReserveChangedDelegate() = 0;
};
