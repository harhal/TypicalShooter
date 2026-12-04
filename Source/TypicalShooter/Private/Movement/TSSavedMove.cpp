#include "Movement/TSSavedMove.h"

#include "GameFramework/Character.h"
#include "Movement/MovementStateFlags.h"
#include "Movement/TSCharacterMovementComponent.h"

namespace TSSavedMovePrivate
{
	UTSCharacterMovementComponent* GetMovement(const ACharacter* Character)
	{
		return Character ? Cast<UTSCharacterMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	}
}

void FTSSavedMove::Clear()
{
	Super::Clear();
	RequestedStates.Reset();
}

uint8 FTSSavedMove::GetCompressedFlags() const
{
	return Super::GetCompressedFlags() | MovementStateFlags::ToFlags(RequestedStates);
}

bool FTSSavedMove::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, const float MaxDelta) const
{
	const FTSSavedMove* Other = static_cast<const FTSSavedMove*>(NewMove.Get());
	return RequestedStates == Other->RequestedStates && Super::CanCombineWith(NewMove, Character, MaxDelta);
}

void FTSSavedMove::SetMoveFor(ACharacter* Character, const float InDeltaTime, FVector const& NewAccel,
	FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(Character, InDeltaTime, NewAccel, ClientData);
	if (const UTSCharacterMovementComponent* Movement = TSSavedMovePrivate::GetMovement(Character))
	{
		RequestedStates = Movement->GetRequestedStates();
	}
}

void FTSSavedMove::PrepMoveFor(ACharacter* Character)
{
	Super::PrepMoveFor(Character);
	if (UTSCharacterMovementComponent* Movement = TSSavedMovePrivate::GetMovement(Character))
	{
		Movement->SetRequestedStates(RequestedStates);
	}
}
