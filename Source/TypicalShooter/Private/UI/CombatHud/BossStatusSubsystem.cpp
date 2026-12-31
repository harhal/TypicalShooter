#include "UI/CombatHud/BossStatusSubsystem.h"

void UBossStatusSubsystem::Report(const AActor& InBoss, const FHudBoss& Status)
{
	if (!Status.IsFighting())
	{
		Forget(InBoss);
		return;
	}
	Boss = &InBoss;
	Shown = Status;
	BossChanged.Broadcast();
}

void UBossStatusSubsystem::Forget(const AActor& InBoss)
{
	// The next level's boss may be here before the last one is gone (a client).
	if (Boss == &InBoss)
	{
		Boss.Reset();
		Shown = FHudBoss();
		BossChanged.Broadcast();
	}
}
