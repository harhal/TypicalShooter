// Which state the lamp row of each level object shows (StateIndicators R5). Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/States/TileState.h"
#include "StateIndicators/StateIndicatorPattern.h"

namespace StateIndicatorMapping
{
	TYPICALSHOOTER_API EStateIndicator ForState(ETileState State);
	/** A ready door that stays open has nothing to show (Hidden). */
	TYPICALSHOOTER_API EStateIndicator ForDoor(ETileState State, bool bStaysOpen);
	TYPICALSHOOTER_API EStateIndicator ForShopOffer(bool bSold);
	/** A ready exit that was used waits for every player: Waiting (TileStates R19). */
	TYPICALSHOOTER_API EStateIndicator ForExit(ETileState State, bool bWaiting);
}
