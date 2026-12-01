// Aim kick of weapon recoil (receiver abilities R12): the server-side attack asks for a kick, the owning client turns
// its control rotation (a client RPC; on an actor no client owns, e.g. an AI pawn, it runs on the server).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponKickComponent.generated.h"

UCLASS(ClassGroup = (Shooting), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UWeaponKickComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponKickComponent();

	/** Server: kicks the aim up by Pitch and sideways by a random yaw within +-MaxYaw, degrees. */
	void Kick(float Pitch, float MaxYaw);

private:
	UFUNCTION(Client, Reliable)
	void ClientKick(float Pitch, float Yaw);

	void ApplyKick(float Pitch, float Yaw) const;
};
