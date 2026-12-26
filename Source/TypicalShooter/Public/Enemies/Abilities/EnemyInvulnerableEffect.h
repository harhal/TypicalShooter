// Invulnerable (enemy behaviour trees R14): while it holds, the enemy has Enemy.State.Invulnerable and takes no shot damage (the
// damage effect is not applied to it). Whoever applies it removes it.

#pragma once

#include "GameplayEffect.h"
#include "EnemyInvulnerableEffect.generated.h"

UCLASS()
class TYPICALSHOOTER_API UEnemyInvulnerableEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UEnemyInvulnerableEffect();
};
