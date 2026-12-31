// Combat HUD, map of the inventory grid (MVP): the view the presenter pushes into. Implemented by SGridMap.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/GridMap_Model.h"

class TYPICALSHOOTER_API IGridMap_View
{
public:
	virtual ~IGridMap_View() = default;

	/** The grid as of now; the view cools the slots by itself until the next push. */
	virtual void SetMap(const FGridMap& Map) = 0;
};
