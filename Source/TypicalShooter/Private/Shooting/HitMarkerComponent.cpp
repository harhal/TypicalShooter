#include "Shooting/HitMarkerComponent.h"

#include "GameFramework/Actor.h"

UHitMarkerComponent::UHitMarkerComponent()
{
	SetIsReplicatedByDefault(true); // for the client RPC
}

void UHitMarkerComponent::Report(const FHitMarker& Marker)
{
	ClientShowHitMarker(Marker); // runs here in standalone / on a listen server's own pawn
}

UHitMarkerComponent* UHitMarkerComponent::FindFor(const AActor* Shooter)
{
	return Shooter ? Shooter->FindComponentByClass<UHitMarkerComponent>() : nullptr;
}

void UHitMarkerComponent::ClientShowHitMarker_Implementation(const FHitMarker Marker)
{
	LastMarker = Marker;
	++ReceivedCount;
	HitMarkerNative.Broadcast(Marker);
}
