#include "Enemies/Abilities/EnemyTags.h"

namespace EnemyTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Staggered, "Enemy.State.Staggered", "Staggered: no attack goes on or starts");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Duration, "Enemy.Data.Duration", "Duration of an enemy effect, set by its caller");
}
