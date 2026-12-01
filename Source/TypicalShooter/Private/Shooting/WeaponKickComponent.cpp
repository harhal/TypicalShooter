#include "Shooting/WeaponKickComponent.h"

#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

UWeaponKickComponent::UWeaponKickComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UWeaponKickComponent::Kick(const float Pitch, const float MaxYaw)
{
	if (Pitch == 0.f && MaxYaw == 0.f)
	{
		return;
	}
	ClientKick(Pitch, FMath::FRandRange(-MaxYaw, MaxYaw));
}

void UWeaponKickComponent::ClientKick_Implementation(const float Pitch, const float Yaw)
{
	ApplyKick(Pitch, Yaw);
}

void UWeaponKickComponent::ApplyKick(const float Pitch, const float Yaw) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (AController* Controller = Pawn ? Pawn->GetController() : nullptr)
	{
		// The control rotation is the client's own: the next view update clamps the pitch as usual.
		Controller->SetControlRotation(Controller->GetControlRotation() + FRotator(Pitch, Yaw, 0.f));
	}
}
