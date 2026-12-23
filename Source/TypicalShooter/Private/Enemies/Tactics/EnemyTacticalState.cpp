#include "Enemies/Tactics/EnemyTacticalState.h"

FString EnemyTacticalState::Describe(const EEnemyTacticalState State, const EEnemyRepositionReason LastReason)
{
	const FString Name = StaticEnum<EEnemyTacticalState>()->GetNameStringByValue(static_cast<int64>(State));
	return LastReason == EEnemyRepositionReason::None ? Name : Name / EnemyReposition::GetReasonName(LastReason);
}
