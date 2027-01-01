#include "Push/PushRelayComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/PushMovement.h"

UPushRelayComponent::UPushRelayComponent()
{
	SetIsReplicatedByDefault(true);
}

void UPushRelayComponent::Tell(const FVector& Velocity, const float Lift, const float Duration)
{
	const ACharacter* Character = CastChecked<ACharacter>(GetOwner());
	if (Character->IsPlayerControlled() && !Character->IsLocallyControlled())
	{
		const FNetworkPredictionData_Server_Character* Moves = Character->GetCharacterMovement()->GetPredictionData_Server_Character();
		ClientPushed(Velocity, Lift, Duration, Moves->CurrentClientTimeStamp);
	}
}

void UPushRelayComponent::ClientPushed_Implementation(const FVector_NetQuantize10 Velocity, const float Lift, const float Duration, const float ClientTime)
{
	ACharacter& Character = *CastChecked<ACharacter>(GetOwner());
	// On the server the push is as far already as the client has moved since; the clock of the moves starts anew at times.
	const float Elapsed = FMath::Max(0.f, Character.GetCharacterMovement()->GetPredictionData_Client_Character()->CurrentTimeStamp - ClientTime);
	if (Elapsed < Duration)
	{
		PushMovement::Start(Character, Velocity, Lift, Duration, Elapsed);
	}
}
