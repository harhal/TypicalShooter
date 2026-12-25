// Native gameplay tags of the enemies: what state an enemy is in (granted by gameplay effects, read by the behaviour
// trees and the abilities) and the set-by-caller keys of those effects.

#pragma once

#include "NativeGameplayTags.h"

namespace EnemyTags
{
	/** Staggered (enemy tactics R3): no attack goes on or starts. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Staggered);

	/** Set-by-caller duration of an enemy effect, seconds. */
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Data_Duration);
}
