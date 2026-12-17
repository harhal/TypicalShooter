#include "UI/HoldToDestroy.h"

#include "InventoryItem.h"

UInventoryItem* FHoldToDestroy::Tick(const bool bHeld, UInventoryItem* Candidate, const float DeltaTime)
{
	if (!bHeld)
	{
		Stop(false);
		return nullptr;
	}
	if (bWaitForRelease)
	{
		return nullptr;
	}
	if (!bStarted)
	{
		bStarted = true;
		Item = Candidate;
	}
	if (!Candidate || Item.Get() != Candidate)
	{
		Stop(true);
		return nullptr;
	}
	HeldTime += DeltaTime;
	if (HeldTime < Duration)
	{
		return nullptr;
	}
	Stop(true);
	return Candidate;
}

void FHoldToDestroy::Stop(const bool bInWaitForRelease)
{
	Item.Reset();
	HeldTime = 0.f;
	bStarted = false;
	bWaitForRelease = bInWaitForRelease;
}
