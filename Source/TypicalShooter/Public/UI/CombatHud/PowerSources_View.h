// Combat HUD, power sources (MVP): the view the power sources presenter pushes into. Implemented by SPowerSourceList.

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/PowerSourceStatus.h"

class TYPICALSHOOTER_API IPowerSources_View
{
public:
	virtual ~IPowerSources_View() = default;

	/** The sources as of now; the view advances a refill's fill by its FillRate until the next push. */
	virtual void SetSources(const TArray<FPowerSourceStatus>& Sources) = 0;
};
