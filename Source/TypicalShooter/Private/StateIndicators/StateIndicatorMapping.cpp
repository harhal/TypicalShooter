#include "StateIndicators/StateIndicatorMapping.h"

#include "LevelGen/Rooms/LevelBonusElevator.h"

EStateIndicator StateIndicatorMapping::ForDoor(const ELevelDoorState State, const bool bArenaLocked, const bool bUnsealed)
{
	const bool bPlain = State == ELevelDoorState::Open || State == ELevelDoorState::Unlocked || State == ELevelDoorState::Mechanism;
	if (bArenaLocked && bPlain)
	{
		return EStateIndicator::Fight; // a fight in its block (LevelGenerationRules A7)
	}
	switch (State)
	{
	case ELevelDoorState::Arena: return bArenaLocked ? EStateIndicator::Fight : EStateIndicator::Working;
	case ELevelDoorState::Mechanism: return bUnsealed ? EStateIndicator::Working : EStateIndicator::NoPower;
	case ELevelDoorState::Broken: return EStateIndicator::Broken;
	case ELevelDoorState::Open:
	case ELevelDoorState::Secret:
	case ELevelDoorState::Elevator: return EStateIndicator::Hidden;
	default: return EStateIndicator::Working;
	}
}

EStateIndicator StateIndicatorMapping::ForMechanism(const bool bActive)
{
	return bActive ? EStateIndicator::Working : EStateIndicator::NoPower;
}

EStateIndicator StateIndicatorMapping::ForShopOffer(const bool bSold)
{
	return bSold ? EStateIndicator::Working : EStateIndicator::NoPower;
}

EStateIndicator StateIndicatorMapping::ForExit(const bool bOpen, const bool bWaiting)
{
	return !bOpen ? EStateIndicator::Fight : bWaiting ? EStateIndicator::NoPower : EStateIndicator::Working;
}

EStateIndicator StateIndicatorMapping::ForBonusElevator(const ELevelBonusElevatorState State)
{
	switch (State)
	{
	case ELevelBonusElevatorState::Waiting: return EStateIndicator::Hidden;
	case ELevelBonusElevatorState::Launched: return EStateIndicator::Fight;
	default: return EStateIndicator::Working;
	}
}
