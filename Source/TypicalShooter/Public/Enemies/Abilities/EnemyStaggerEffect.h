// The stagger of an enemy (enemy behaviour trees R6): grants Enemy.State.Staggered for the duration its caller sets
// (Enemy.Data.Duration). The component that applies it holds the numbers, so there is nothing to edit here.

#pragma once

#include "GameplayEffect.h"
#include "EnemyStaggerEffect.generated.h"

UCLASS(NotBlueprintable)
class TYPICALSHOOTER_API UEnemyStaggerEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UEnemyStaggerEffect();
};
