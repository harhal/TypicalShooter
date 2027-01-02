// Whom a service robot attacks (ServiceRobots R7-R9), a pure function: nobody while it has no reason to.

#pragma once

#include "CoreMinimal.h"

class APawn;

namespace ServiceRobotAlert
{
	struct FFacts
	{
		/** The player the guards are after; null: they know of nobody, or there are none. */
		APawn* GuardsTarget = nullptr;

		/** The living player who shot at it or at a robot next to it; null: nobody did. */
		APawn* Shooter = nullptr;

		float SecondsSinceShot = 0.f;

		/** It stands in a station: it is out of the game. */
		bool bInStation = false;
	};

	/** Null: it works. Who shot it comes first, for GrudgeTime seconds. */
	TYPICALSHOOTER_API APawn* ChooseFoe(const FFacts& Facts, float GrudgeTime);
}
