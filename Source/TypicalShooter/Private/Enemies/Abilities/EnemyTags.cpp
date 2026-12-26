#include "Enemies/Abilities/EnemyTags.h"

namespace EnemyTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Staggered, "Enemy.State.Staggered", "Staggered: no attack goes on or starts");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Ritual, "Enemy.Ability.Ritual", "The summoner's ritual");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Mark, "Enemy.Ability.Mark", "The caster's mark");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Channel, "Enemy.Ability.Channel", "The hacker's channel");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Ritual, "Enemy.Cooldown.Ritual", "The next ritual is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Mark, "Enemy.Cooldown.Mark", "The next mark is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Channel, "Enemy.Cooldown.Channel", "The next channel is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Duration, "Enemy.Data.Duration", "Duration of an enemy effect, set by its caller");
}
