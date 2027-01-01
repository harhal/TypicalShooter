// Hits that stun an enemy as its type is authored, for the tests of the stun (push and stun R7).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyCharacter.h"
#include "Push/Push.h"
#include "Push/PushableComponent.h"

namespace PushTest
{
	/** A hit with this share of the stun that stuns Enemy, and no push. */
	inline void HitWithStun(AEnemyCharacter& Enemy, const float ShareOfThreshold)
	{
		const FPushableSettings& Settings = Enemy.GetPushable()->Settings;
		FPush Push;
		Push.Stun = ShareOfThreshold * Settings.StunThreshold / (1.f - Settings.StunResistance);
		Push.ApplyTo(Enemy);
	}

	inline void Stun(AEnemyCharacter& Enemy)
	{
		HitWithStun(Enemy, 1.01f);
	}
}

#endif
