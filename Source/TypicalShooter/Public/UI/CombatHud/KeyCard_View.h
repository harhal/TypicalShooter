// Combat HUD, key card icon (MVP): the view the key card presenter pushes into. Implemented by SKeyCardIcon.

#pragma once

#include "CoreMinimal.h"

class TYPICALSHOOTER_API IKeyCard_View
{
public:
	virtual ~IKeyCard_View() = default;

	/** False also without a model: nothing to show. */
	virtual void SetHasKeyCard(bool bHasKeyCard) = 0;
};
