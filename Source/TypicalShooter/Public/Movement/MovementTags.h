// Native gameplay tags of the locomotion feature (Docs/Features/Locomotion.md).

#pragma once

#include "NativeGameplayTags.h"

namespace MovementTags
{
	/** Parent of the movement states: active states live on UTSCharacterMovementComponent and drive its modifiers. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Movement_State);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Movement_State_Sprinting);

	/** Movement abilities; attacks cancel Ability.Movement.Sprint. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Movement_Sprint);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Movement_Dodge);
}
