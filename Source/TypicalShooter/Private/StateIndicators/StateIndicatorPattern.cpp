#include "StateIndicators/StateIndicatorPattern.h"

#include "StateIndicators/StateIndicatorSettings.h"

TArray<EArenaLampState> StateIndicatorPattern::GetLamps(const EStateIndicator State)
{
	using L = EArenaLampState;
	switch (State)
	{
	case EStateIndicator::Working: return { L::On, L::On, L::On };
	case EStateIndicator::Fight:
	case EStateIndicator::Waiting: return { L::Blinking, L::Blinking, L::Blinking };
	case EStateIndicator::NoPower: return { L::Off, L::On, L::Off };
	case EStateIndicator::Broken: return { L::On, L::Off, L::On };
	default: return {};
	}
}

EHudColor StateIndicatorPattern::GetColor(const EStateIndicator State)
{
	switch (State)
	{
	case EStateIndicator::Fight: return EHudColor::Danger;
	case EStateIndicator::NoPower: return EHudColor::Interactive;
	case EStateIndicator::Broken: return EHudColor::Hell;
	default: return EHudColor::Player;
	}
}

bool StateIndicatorPattern::IsLit(const EStateIndicator State, const int32 Index, const float Time)
{
	const TArray<EArenaLampState> Lamps = GetLamps(State);
	if (!Lamps.IsValidIndex(Index))
	{
		return false;
	}
	const UStateIndicatorSettings* Settings = GetDefault<UStateIndicatorSettings>();
	const bool bGlitch = State == EStateIndicator::Broken && FMath::Fmod(FMath::Max(Time, 0.f), Settings->GlitchPeriod) < Settings->GlitchLength;
	return !bGlitch && ArenaPuzzleLamps::IsLit(Lamps[Index], Settings->FightInterval, Time);
}

bool StateIndicatorPattern::IsAnimated(const EStateIndicator State)
{
	return State == EStateIndicator::Fight || State == EStateIndicator::Waiting || State == EStateIndicator::Broken;
}
