#include "Animation/CharacterActionTags.h"

namespace CharacterActionTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action, "Action", "Parent of the one-shot character actions (montages from UCharacterAnimSet)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Fire, "Action.Fire", "A shot of the weapon");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_Interact, "Action.Interact", "Interaction with an object (additive reach)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Action_CoolWeapon, "Action.CoolWeapon", "Active cooling of the weapon, held");
}
