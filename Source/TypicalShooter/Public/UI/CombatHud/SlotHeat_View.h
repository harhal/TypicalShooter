// Combat HUD, heat bars (MVP): the view the heat presenter pushes into. Implemented by SSlotHeatBars.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/SlotHeat_Model.h"

class TYPICALSHOOTER_API ISlotHeat_View
{
public:
	virtual ~ISlotHeat_View() = default;

	/** The slots as of now; the view cools them by itself until the next push. */
	virtual void SetHeats(const TArray<FHudSlotHeat>& Heats) = 0;
};
