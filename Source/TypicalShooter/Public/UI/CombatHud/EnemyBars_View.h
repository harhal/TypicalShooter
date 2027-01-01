// Combat HUD, bars over the enemies (MVP): the view the presenter pushes into. Implemented by SEnemyBars.

#pragma once

#include "CoreMinimal.h"

struct FHudEnemy;

class TYPICALSHOOTER_API IEnemyBars_View
{
public:
	virtual ~IEnemyBars_View() = default;

	/** Empty also without a model. */
	virtual void SetEnemies(const TArray<FHudEnemy>& Enemies) = 0;
};
