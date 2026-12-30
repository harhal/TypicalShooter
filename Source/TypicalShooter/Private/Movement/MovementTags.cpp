#include "Movement/MovementTags.h"

namespace MovementTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_State, "Movement.State", "Parent of the movement states (sprinting, later crouching, sliding...)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Movement_State_Sprinting, "Movement.State.Sprinting", "Sprinting: faster ground movement");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Movement_Sprint, "Ability.Movement.Sprint", "Sprint ability (attacks cancel it)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Movement_Dodge, "Ability.Movement.Dodge", "Dodge ability");
}
