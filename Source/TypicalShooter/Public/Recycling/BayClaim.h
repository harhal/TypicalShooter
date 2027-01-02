// A robot's claim of the bay it is going to (ServiceRobots R15): nobody else goes there until it is released. Server only.

#pragma once

#include "CoreMinimal.h"
#include "SmartObjectRuntime.h"

class UCargoComponent;

class TYPICALSHOOTER_API FBayClaim
{
public:
	FBayClaim() = default;
	UE_NONCOPYABLE(FBayClaim)
	~FBayClaim() { Release(); }

	/** The nearest station within Reach that takes Cargo (an ICargoReceiver) and Fits, free or not; null: none. */
	static AActor* FindNearest(const UWorld& World, const UCargoComponent& Cargo, const FVector& From, float Reach, TFunctionRef<bool(const AActor&)> Fits);

	/** Claims the nearest free one in place of what was claimed before; false: there is none. */
	bool Take(UWorld& World, const UCargoComponent& Cargo, const FVector& From, float Reach, TFunctionRef<bool(const AActor&)> Fits);
	void Release();

	/** Null: nothing is claimed or the station is gone. */
	AActor* GetReceiver() const { return Receiver.Get(); }

private:
	FSmartObjectClaimHandle Handle;
	TWeakObjectPtr<AActor> Receiver;
	TWeakObjectPtr<UWorld> ClaimedIn;
};
