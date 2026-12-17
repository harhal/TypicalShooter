#include "LevelGen/States/TileState.h"

namespace TileStatesImpl
{
	int32 ToBit(const ETileState State)
	{
		return 1 << static_cast<int32>(State);
	}
}

int32 TileStates::MakeStates(const std::initializer_list<ETileState> List)
{
	int32 States = TileStatesImpl::ToBit(ETileState::Ready);
	for (const ETileState State : List)
	{
		States |= TileStatesImpl::ToBit(State);
	}
	return States;
}

bool TileStates::Supports(const int32 States, const ETileState State)
{
	return State == ETileState::Ready || (States & TileStatesImpl::ToBit(State)) != 0;
}

ETileState TileStates::Resolve(const FTileConditions& Conditions, const int32 SupportedStates)
{
	if (Conditions.bBroken && Supports(SupportedStates, ETileState::Broken))
	{
		return ETileState::Broken;
	}
	if (Conditions.bFight && Supports(SupportedStates, ETileState::Sealed))
	{
		return ETileState::Sealed;
	}
	if (!Conditions.bPowered && Supports(SupportedStates, ETileState::AwaitingPower))
	{
		return ETileState::AwaitingPower;
	}
	return ETileState::Ready;
}

bool TileStates::CanUse(const ETileState State)
{
	return State == ETileState::Ready;
}
