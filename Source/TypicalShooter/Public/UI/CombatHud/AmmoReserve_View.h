// Combat HUD, ammo reserve counter (MVP): the view the ammo reserve presenter pushes into. Implemented by
// SAmmoReserveCounter.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/AmmoReserve_Model.h"

class TYPICALSHOOTER_API IAmmoReserve_View
{
public:
	virtual ~IAmmoReserve_View() = default;

	/** Reserves to show (empty = nothing). */
	virtual void SetReserves(const TArray<FHudAmmoReserve>& Reserves) = 0;
};
