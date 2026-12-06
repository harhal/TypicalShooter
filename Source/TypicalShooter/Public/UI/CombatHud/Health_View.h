// Combat HUD, health counter (MVP): the view the health presenter pushes into. Implemented by SHealthCounter.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/Health_Model.h"

class TYPICALSHOOTER_API IHealth_View
{
public:
	virtual ~IHealth_View() = default;

	/** Health to show; Max 0 = no model, show nothing. */
	virtual void SetHealth(const FHudHealth& Health) = 0;
};
