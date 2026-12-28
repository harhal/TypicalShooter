// One-shot character actions played as montages (Docs/Features/Locomotion.md, "Разовые анимации").
// A new action (melee hit, grenade throw, hit react...) = a new tag + montages in the anim sets.

#pragma once

#include "NativeGameplayTags.h"

namespace CharacterActionTags
{
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Fire);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_Interact);
	TYPICALSHOOTER_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Action_CoolWeapon);
}
