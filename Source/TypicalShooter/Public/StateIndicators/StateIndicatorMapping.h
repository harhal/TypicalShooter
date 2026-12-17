// Which state the lamp row of each level object shows (StateIndicators R5). Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/States/TileState.h"
#include "StateIndicators/StateIndicatorPattern.h"

enum class ELevelBonusElevatorState : uint8;

namespace StateIndicatorMapping
{
	TYPICALSHOOTER_API EStateIndicator ForState(ETileState State);
	/** A ready door that stays open has nothing to show (Hidden). */
	TYPICALSHOOTER_API EStateIndicator ForDoor(ETileState State, bool bStaysOpen);
	TYPICALSHOOTER_API EStateIndicator ForMechanism(bool bActive);
	TYPICALSHOOTER_API EStateIndicator ForShopOffer(bool bSold);
	/** An exit stays closed until the level's waves are cleared; used, its cab waits for every player: NoPower. */
	TYPICALSHOOTER_API EStateIndicator ForExit(bool bOpen, bool bWaiting = false);
	/** Waiting for its puzzle: Hidden (the puzzle's progress row shows it). */
	TYPICALSHOOTER_API EStateIndicator ForBonusElevator(ELevelBonusElevatorState State);
}
