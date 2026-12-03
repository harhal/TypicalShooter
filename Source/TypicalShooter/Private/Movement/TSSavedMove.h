// Client prediction of the locomotion movement states: saved moves carry the requested states (as compressed flags
// on the wire, see MovementStateFlags) so the server and replays move with the same requests as the client did.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTagContainer.h"

class FTSSavedMove : public FSavedMove_Character
{
public:
	using Super = FSavedMove_Character;

	virtual void Clear() override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* Character, float MaxDelta) const override;
	virtual void SetMoveFor(ACharacter* Character, float InDeltaTime, FVector const& NewAccel,
		FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void PrepMoveFor(ACharacter* Character) override;

private:
	FGameplayTagContainer RequestedStates;
};

class FTSNetworkPredictionData_Client : public FNetworkPredictionData_Client_Character
{
public:
	explicit FTSNetworkPredictionData_Client(const UCharacterMovementComponent& Movement)
		: FNetworkPredictionData_Client_Character(Movement)
	{
	}

	virtual FSavedMovePtr AllocateNewMove() override { return FSavedMovePtr(new FTSSavedMove()); }
};
