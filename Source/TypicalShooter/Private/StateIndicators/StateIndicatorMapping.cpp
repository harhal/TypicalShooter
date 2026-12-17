#include "StateIndicators/StateIndicatorMapping.h"

#include "LevelGen/Rooms/LevelBonusElevator.h"

EStateIndicator StateIndicatorMapping::ForState(const ETileState State)
{
	switch (State)
	{
	case ETileState::Broken: return EStateIndicator::Broken;
	case ETileState::Sealed: return EStateIndicator::Fight;
	case ETileState::AwaitingPower: return EStateIndicator::NoPower;
	default: return EStateIndicator::Working;
	}
}

EStateIndicator StateIndicatorMapping::ForDoor(const ETileState State, const bool bStaysOpen)
{
	return State == ETileState::Ready && bStaysOpen ? EStateIndicator::Hidden : ForState(State);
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
