// Combat HUD, boss health bar (MVP): the view the boss presenter pushes into. Implemented by SBossHealthBar.

#pragma once

#include "CoreMinimal.h"

struct FHudBoss;

class TYPICALSHOOTER_API IBossHealth_View
{
public:
	virtual ~IBossHealth_View() = default;

	/** Not fighting also without a model: nothing to show. */
	virtual void SetBoss(const FHudBoss& Boss) = 0;
};
