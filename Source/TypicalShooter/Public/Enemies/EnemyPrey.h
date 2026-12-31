// Whom enemies fight (BossCentaur R24): the players who live. The body of a dead one stays in the level until the run ends.

#pragma once

#include "CoreMinimal.h"

class APawn;
class UWorld;

namespace EnemyPrey
{
	/** Server: the pawns of the living players. */
	TYPICALSHOOTER_API TArray<APawn*> FindLiving(const UWorld& World);
}
