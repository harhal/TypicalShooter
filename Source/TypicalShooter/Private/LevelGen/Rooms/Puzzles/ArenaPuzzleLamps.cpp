#include "LevelGen/Rooms/Puzzles/ArenaPuzzleLamps.h"

#include "LevelGen/States/LevelStateSettings.h"

TArray<EArenaLampState> ArenaPuzzleLamps::GetStates(const FArenaPuzzleProgress& Progress)
{
	using L = EArenaLampState;
	const bool bSolved = Progress.State == EArenaPuzzleState::Solved;
	const bool bFollowUp = Progress.State == EArenaPuzzleState::FollowUp;
	const L CountedLamp = Progress.IsTiming() && !bSolved && !bFollowUp ? L::Blinking : L::On;
	TArray<L> States;
	for (int32 Index = 0; Index < Progress.Triggers; ++Index)
	{
		const bool bLit = bSolved || bFollowUp || (Progress.State == EArenaPuzzleState::Active && Index < Progress.Counted);
		States.Add(bLit ? CountedLamp : L::Off);
	}
	if (Progress.bFollowUp)
	{
		States.Add(bSolved ? L::On : bFollowUp ? L::Blinking : L::Off);
	}
	return States;
}

float ArenaPuzzleLamps::GetBlinkInterval(const float TimeLeft, const float TimeLimit)
{
	const float Share = TimeLimit > 0.f ? FMath::Clamp(TimeLeft / TimeLimit, 0.f, 1.f) : 1.f;
	return FMath::Lerp(ULevelStateSettings::Get().PuzzleFastBlink, ULevelStateSettings::Get().PuzzleSlowBlink, Share);
}

bool ArenaPuzzleLamps::IsLit(const EArenaLampState State, const float Interval, const float Time)
{
	switch (State)
	{
	case EArenaLampState::On: return true;
	case EArenaLampState::Blinking: return Interval <= 0.f || FMath::Fmod(FMath::Max(Time, 0.f), Interval) < 0.5f * Interval;
	default: return false;
	}
}
