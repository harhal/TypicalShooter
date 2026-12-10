// The player's hit markers (enemy tactics R26): the server reports every hit of the pawn's projectiles on a damage
// receiver (Report), only this pawn's owning client gets it (client RPC) and the crosshair shows it.

#pragma once

#include "Components/ActorComponent.h"
#include "Shooting/HitMarker.h"
#include "HitMarkerComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FHitMarkerNative, const FHitMarker& /*Marker*/);

UCLASS(ClassGroup = (Shooting), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UHitMarkerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHitMarkerComponent();

	/** Server: a projectile of this pawn hit something that takes damage. */
	void Report(const FHitMarker& Marker);

	/** Fires on the owning client for every marker. */
	FHitMarkerNative& GetHitMarkerDelegate() { return HitMarkerNative; }

	/** Markers received on this machine, and the last one. */
	int32 GetReceivedCount() const { return ReceivedCount; }
	const FHitMarker& GetLastMarker() const { return LastMarker; }

	/** The pawn's hit marker component, if the shooter is a pawn that has one. */
	static UHitMarkerComponent* FindFor(const AActor* Shooter);

private:
	UFUNCTION(Client, Unreliable)
	void ClientShowHitMarker(FHitMarker Marker);

	FHitMarkerNative HitMarkerNative;
	FHitMarker LastMarker;
	int32 ReceivedCount = 0;
};
