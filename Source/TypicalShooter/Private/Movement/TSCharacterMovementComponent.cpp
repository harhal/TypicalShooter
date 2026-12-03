#include "Movement/TSCharacterMovementComponent.h"

#include "Movement/MovementTags.h"

UTSCharacterMovementComponent::UTSCharacterMovementComponent()
{
	StateModifiers.Add(MovementTags::Movement_State_Sprinting, { 1.5f, 1.f });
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

float UTSCharacterMovementComponent::GetMaxSpeed() const
{
	return Super::GetMaxSpeed() * CombineActiveModifiers().SpeedMultiplier;
}

float UTSCharacterMovementComponent::GetMaxAcceleration() const
{
	return Super::GetMaxAcceleration() * CombineActiveModifiers().AccelerationMultiplier;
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
