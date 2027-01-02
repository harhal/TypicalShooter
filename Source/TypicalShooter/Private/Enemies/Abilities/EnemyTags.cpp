#include "Enemies/Abilities/EnemyTags.h"

namespace EnemyTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Staggered, "Enemy.State.Staggered", "Staggered: no attack goes on or starts");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Stunned, "Enemy.State.Stunned", "Stunned by pushes and stun: staggered for seconds");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Ritual, "Enemy.Ability.Ritual", "The summoner's ritual");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Mark, "Enemy.Ability.Mark", "The caster's mark");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Link, "Enemy.Ability.Link", "The buffer's link");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Lunge, "Enemy.Ability.Lunge", "The lunge that ends in a bite");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_TakeOff, "Enemy.Ability.TakeOff", "The imp drone's take-off");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dash, "Enemy.Ability.Dash", "The imp drone's dash");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Slam, "Enemy.Ability.Slam", "The centaur's slam with the bucket");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Rockets, "Enemy.Ability.Rockets", "The centaur's rocket storm");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Ram, "Enemy.Ability.Ram", "The centaur's galloping ram");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Drink, "Enemy.Ability.Drink", "The leech drinks a puddle");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_LeechBite, "Enemy.Ability.LeechBite", "The leech jumps at who shot it and bites");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Shred, "Enemy.Ability.Shred", "The scavenger grinds a pile of scrap");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Dock, "Enemy.Ability.Dock", "A service robot goes into a station");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Flying, "Enemy.State.Flying", "The imp drone has taken off");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Hostile, "Enemy.State.Hostile", "A service robot attacks instead of working");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(State_Invulnerable, "Enemy.State.Invulnerable", "The enemy takes no damage");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Ritual, "Enemy.Cooldown.Ritual", "The next ritual is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Mark, "Enemy.Cooldown.Mark", "The next mark is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Channel, "Enemy.Cooldown.Channel", "The next channel is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Link, "Enemy.Cooldown.Link", "The next link is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Slam, "Enemy.Cooldown.Slam", "The next slam is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Rockets, "Enemy.Cooldown.Rockets", "The next rocket storm is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_Ram, "Enemy.Cooldown.Ram", "The next ram is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_LeechBite, "Enemy.Cooldown.LeechBite", "The next bite is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_HostLeap, "Enemy.Ability.HostLeap", "The tie parasite jumps on a worker's neck");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_TieSting, "Enemy.Ability.TieSting", "The tie parasite stings from a worker's neck");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_TieNip, "Enemy.Ability.TieNip", "The loose tie parasite stings");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_HostLeap, "Enemy.Cooldown.HostLeap", "The next jump on a worker is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_TieSting, "Enemy.Cooldown.TieSting", "The next sting from a neck is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Cooldown_TieNip, "Enemy.Cooldown.TieNip", "The next loose sting is not ready yet");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Data_Duration, "Enemy.Data.Duration", "Duration of an enemy effect, set by its caller");
}
