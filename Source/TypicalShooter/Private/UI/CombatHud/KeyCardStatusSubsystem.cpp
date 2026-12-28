#include "UI/CombatHud/KeyCardStatusSubsystem.h"

void UKeyCardStatusSubsystem::ReportTaken(const AActor& Card)
{
	if (TakenCard != &Card)
	{
		TakenCard = &Card;
		KeyCardChanged.Broadcast();
	}
}

void UKeyCardStatusSubsystem::Forget(const AActor& Card)
{
	// The next level's card may be here before the last one is gone (a client).
	if (TakenCard == &Card)
	{
		TakenCard.Reset();
		KeyCardChanged.Broadcast();
	}
}
