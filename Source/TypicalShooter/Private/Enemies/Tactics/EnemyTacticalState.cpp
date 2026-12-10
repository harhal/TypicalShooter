#include "Enemies/Tactics/EnemyTacticalState.h"

namespace EnemyTacticalState::Private
{
	const TCHAR* Tag(const EEnemyTacticalState State)
	{
		switch (State)
		{
		case EEnemyTacticalState::Moving: return TEXT("MOVE");
		case EEnemyTacticalState::Holding: return TEXT("HOLD");
		case EEnemyTacticalState::InCover: return TEXT("COVER");
		case EEnemyTacticalState::Peeking: return TEXT("PEEK");
		case EEnemyTacticalState::Retreating: return TEXT("RETREAT");
		case EEnemyTacticalState::Staggered: return TEXT("STAGGER");
		default: return TEXT("IDLE");
		}
	}
}

FString EnemyTacticalState::Describe(const EEnemyTacticalState State, const EEnemyRepositionReason LastReason)
{
	const FString Tag = Private::Tag(State);
	return LastReason == EEnemyRepositionReason::None
		? Tag
		: FString::Printf(TEXT("%s (%s)"), *Tag, *EnemyReposition::GetReasonName(LastReason));
}
