#include "Recycling/BayClaim.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Recycling/CargoReceiver.h"
#include "SmartObjectComponent.h"
#include "SmartObjectRequestTypes.h"
#include "SmartObjectSubsystem.h"

namespace BayClaimPrivate
{
	struct FFound
	{
		AActor* Receiver = nullptr;
		FSmartObjectSlotHandle Slot;
	};

	/** The nearest station within Reach that takes Cargo and Fits; bFree: and can be claimed and gone into now. */
	FFound FindNearest(const UWorld& World, const UCargoComponent& Cargo, const FVector& From, const float Reach, const bool bFree, const TFunctionRef<bool(const AActor&)> Fits)
	{
		FFound Nearest;
		const USmartObjectSubsystem* Places = World.GetSubsystem<USmartObjectSubsystem>();
		if (!Places)
		{
			return Nearest;
		}
		FSmartObjectRequestFilter Filter;
		Filter.bShouldIncludeClaimedSlots = !bFree;
		// The places lie in a grid whose cells are gone through: never the whole world.
		TArray<FSmartObjectRequestResult> Found;
		Places->FindSmartObjects(FSmartObjectRequest(FBox::BuildAABB(From, FVector(Reach)), Filter), Found, FConstStructView());
		double NearestDistSq = TNumericLimits<double>::Max();
		for (const FSmartObjectRequestResult& Result : Found)
		{
			const USmartObjectComponent* Place = Places->GetSmartObjectComponentByRequestResult(Result);
			AActor* Actor = Place ? Place->GetOwner() : nullptr;
			const ICargoReceiver* Receiver = Cast<ICargoReceiver>(Actor);
			if (!Receiver || !Receiver->Accepts(Cargo) || !Fits(*Actor) || (bFree && !Receiver->IsFree()))
			{
				continue;
			}
			const double DistSq = FVector::DistSquared(Receiver->GetApproach(), From);
			if (DistSq < NearestDistSq)
			{
				NearestDistSq = DistSq;
				Nearest = {Actor, Result.SlotHandle};
			}
		}
		return Nearest;
	}
}

AActor* FBayClaim::FindNearest(const UWorld& World, const UCargoComponent& Cargo, const FVector& From, const float Reach, const TFunctionRef<bool(const AActor&)> Fits)
{
	return BayClaimPrivate::FindNearest(World, Cargo, From, Reach, false, Fits).Receiver;
}

bool FBayClaim::Take(UWorld& World, const UCargoComponent& Cargo, const FVector& From, const float Reach, const TFunctionRef<bool(const AActor&)> Fits)
{
	Release();
	const BayClaimPrivate::FFound Found = BayClaimPrivate::FindNearest(World, Cargo, From, Reach, true, Fits);
	if (!Found.Receiver)
	{
		return false;
	}
	Handle = World.GetSubsystem<USmartObjectSubsystem>()->MarkSlotAsClaimed(Found.Slot, ESmartObjectClaimPriority::Normal);
	if (!Handle.IsValid())
	{
		return false;
	}
	Receiver = Found.Receiver;
	ClaimedIn = &World;
	return true;
}

void FBayClaim::Release()
{
	const UWorld* World = ClaimedIn.Get();
	USmartObjectSubsystem* Places = World ? World->GetSubsystem<USmartObjectSubsystem>() : nullptr;
	if (Places && Receiver.IsValid() && Handle.IsValid())
	{
		Places->MarkSlotAsFree(Handle);
	}
	Handle.Invalidate();
	Receiver = nullptr;
	ClaimedIn = nullptr;
}
