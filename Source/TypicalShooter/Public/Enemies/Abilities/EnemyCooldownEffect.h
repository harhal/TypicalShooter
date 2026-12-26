// The pause after an enemy ability (enemy behaviour trees R5). The ability that applies it sets the duration
// (Enemy.Data.Duration) and the cooldown tag it grants, so one effect serves them all.

#pragma once

#include "GameplayEffect.h"
#include "EnemyCooldownEffect.generated.h"

UCLASS(NotBlueprintable)
class TYPICALSHOOTER_API UEnemyCooldownEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UEnemyCooldownEffect();
};
