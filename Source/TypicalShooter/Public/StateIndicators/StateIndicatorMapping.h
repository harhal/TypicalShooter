// Which state the lamp row of each level object shows (StateIndicators R5). Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "StateIndicators/StateIndicatorPattern.h"

enum class ELevelBonusElevatorState : uint8;

namespace StateIndicatorMapping
{
	/** Open doorways have nothing to show; reward room walls and bonus elevator doors show their puzzle's progress row
	 *  instead (Hidden). */
	TYPICALSHOOTER_API EStateIndicator ForDoor(ELevelDoorState State, bool bArenaLocked, bool bUnsealed);
	TYPICALSHOOTER_API EStateIndicator ForMechanism(bool bActive);
	TYPICALSHOOTER_API EStateIndicator ForShopOffer(bool bSold);
	/** An exit stays closed until the level's waves are cleared; used, its cab waits for every player: NoPower. */
	TYPICALSHOOTER_API EStateIndicator ForExit(bool bOpen, bool bWaiting = false);
	/** Waiting for its puzzle: Hidden (the puzzle's progress row shows it). */
	TYPICALSHOOTER_API EStateIndicator ForBonusElevator(ELevelBonusElevatorState State);
}
