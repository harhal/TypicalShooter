// Native gameplay tags of the enemies: what state an enemy is in (granted by gameplay effects, read by the behaviour
// trees and the abilities), which ability is which, and the set-by-caller keys of those effects.

#pragma once

#include "NativeGameplayTags.h"

namespace EnemyTags
{
	/** Staggered (enemy tactics R3): no attack goes on or starts. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Staggered);

	/** Asset tags of the abilities, by which the trees and the enemies' own code find them. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Ritual);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Mark);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ability_Channel);

	/** The pauses between their uses. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Ritual);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Mark);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Cooldown_Channel);

	/** Set-by-caller duration of an enemy effect, seconds. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Duration);
}
