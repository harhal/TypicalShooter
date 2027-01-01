#include "Movement/TSCharacterMovementComponent.h"

#include "Movement/MovementStateFlags.h"
#include "Movement/MovementTags.h"
#include "Movement/TSSavedMove.h"

UTSCharacterMovementComponent::UTSCharacterMovementComponent()
{
}

void UTSCharacterMovementComponent::SetStateRequested(const FGameplayTag State, const bool bRequested)
{
	if (bRequested)
	{
		RequestedStates.AddTag(State);
	}
	else
	{
		RequestedStates.RemoveTag(State);
	}
}

void UTSCharacterMovementComponent::SetStateActive(const FGameplayTag State, const bool bActive)
{
	if (bActive)
	{
		ActiveStates.AddTag(State);
	}
	else
	{
		ActiveStates.RemoveTag(State);
	}
}

FVector UTSCharacterMovementComponent::GetOwnVelocity() const
{
	// As the engine does before the next move: what was set since the last one belongs to the character itself.
	return CurrentRootMotion.bIsAdditiveVelocityApplied ? CurrentRootMotion.LastPreAdditiveVelocity + Velocity - LastUpdateVelocity : Velocity;
}

void UTSCharacterMovementComponent::SetOwnVelocity(const FVector& NewVelocity)
{
	Velocity += NewVelocity - GetOwnVelocity();
}

void UTSCharacterMovementComponent::StopMovementImmediately()
{
	if (MovementMode == MOVE_None)
	{
		Super::StopMovementImmediately();
		return;
	}
	SetOwnVelocity(IsFalling() ? FVector(0.0, 0.0, GetOwnVelocity().Z) : FVector::ZeroVector);
	// The rest of what the engine does here.
	UpdateComponentVelocity();
	StopActiveMovement();
}

float UTSCharacterMovementComponent::GetMaxSpeed() const
{
	return Super::GetMaxSpeed() * CombineActiveModifiers().SpeedMultiplier;
}

float UTSCharacterMovementComponent::GetMaxAcceleration() const
{
	return Super::GetMaxAcceleration() * CombineActiveModifiers().AccelerationMultiplier;
}

FNetworkPredictionData_Client* UTSCharacterMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		UTSCharacterMovementComponent* MutableThis = const_cast<UTSCharacterMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FTSNetworkPredictionData_Client(*this);
	}
	return ClientPredictionData;
}

void UTSCharacterMovementComponent::UpdateFromCompressedFlags(const uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	MovementStateFlags::ApplyFlags(Flags, RequestedStates);
}

void UTSCharacterMovementComponent::UpdateCharacterStateBeforeMovement(const float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
	RefreshActiveStates();
}

bool UTSCharacterMovementComponent::CanEnterState(const FGameplayTag State) const
{
	if (State == MovementTags::Movement_State_Sprinting)
	{
		return CanSprint();
	}
	return true;
}

void UTSCharacterMovementComponent::RefreshActiveStates()
{
	// Requested now or before: a withdrawn request ends its state; states set directly (never requested) stay.
	FGameplayTagContainer Evaluated = RequestedStates;
	Evaluated.AppendTags(WasRequested);
	for (const FGameplayTag& State : Evaluated)
	{
		SetStateActive(State, RequestedStates.HasTagExact(State) && CanEnterState(State));
	}
	WasRequested = RequestedStates;
}

bool UTSCharacterMovementComponent::CanSprint() const
{
	if (!IsMovingOnGround() || !UpdatedComponent)
	{
		return false;
	}
	const FVector InputDirection = Acceleration.GetSafeNormal2D();
	if (InputDirection.IsZero())
	{
		return false;
	}
	const FVector Forward = UpdatedComponent->GetForwardVector().GetSafeNormal2D();
	return FVector::DotProduct(InputDirection, Forward) >= FMath::Cos(FMath::DegreesToRadians(SprintMaxInputAngle)) - KINDA_SMALL_NUMBER;
}

FMovementStateModifiers UTSCharacterMovementComponent::CombineActiveModifiers() const
{
	FMovementStateModifiers Combined;
	for (const FGameplayTag& State : ActiveStates)
	{
		if (const FMovementStateModifiers* Modifiers = StateModifiers.Find(State))
		{
			Combined.SpeedMultiplier *= Modifiers->SpeedMultiplier;
			Combined.AccelerationMultiplier *= Modifiers->AccelerationMultiplier;
		}
	}
	return Combined;
}
