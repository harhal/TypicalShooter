#include "UI/HoldToDestroy.h"

#include "InventoryItem.h"
#include "UI/InventoryUISettings.h"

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
	if (HeldTime < UInventoryUISettings::Get().DestroyHoldTime)
	{
		return nullptr;
	}
	Stop(true);
	return Candidate;
}

float FHoldToDestroy::GetProgress() const
{
	const float HoldTime = UInventoryUISettings::Get().DestroyHoldTime;
	return Item.IsValid() && HoldTime > 0.f ? FMath::Clamp(HeldTime / HoldTime, 0.f, 1.f) : 0.f;
}

void FHoldToDestroy::Stop(const bool bInWaitForRelease)
{
	Item.Reset();
	HeldTime = 0.f;
	bStarted = false;
	bWaitForRelease = bInWaitForRelease;
}
