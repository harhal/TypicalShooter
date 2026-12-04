#include "Movement/MovementStateFlags.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Movement/MovementTags.h"

namespace MovementStateFlagsPrivate
{
	struct FPredictedState
	{
		FGameplayTag State;
		uint8 Flag;
	};

	/** Predicted states and their bits; FLAG_Custom_1..3 are free for crouch / slide / wall run. */
	TConstArrayView<FPredictedState> GetPredictedStates()
	{
		static const FPredictedState States[] = {
			{ MovementTags::Movement_State_Sprinting, FSavedMove_Character::FLAG_Custom_0 },
		};
		return States;
	}
}

uint8 MovementStateFlags::ToFlags(const FGameplayTagContainer& States)
{
	uint8 Flags = 0;
	for (const MovementStateFlagsPrivate::FPredictedState& Predicted : MovementStateFlagsPrivate::GetPredictedStates())
	{
		if (States.HasTagExact(Predicted.State))
		{
			Flags |= Predicted.Flag;
		}
	}
	return Flags;
}

void MovementStateFlags::ApplyFlags(const uint8 Flags, FGameplayTagContainer& States)
{
	for (const MovementStateFlagsPrivate::FPredictedState& Predicted : MovementStateFlagsPrivate::GetPredictedStates())
	{
		if (Flags & Predicted.Flag)
		{
			States.AddTag(Predicted.State);
		}
		else
		{
			States.RemoveTag(Predicted.State);
		}
	}
}
