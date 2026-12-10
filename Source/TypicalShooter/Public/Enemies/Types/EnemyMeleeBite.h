// Whether a melee bite lands (enemy tactics R14): the target must be within reach and inside the arc in front of the
// biter at the end of its lunge, so a player who stepped aside is missed. Horizontal only.

#pragma once

#include "CoreMinimal.h"

namespace EnemyMeleeBite
{
	TYPICALSHOOTER_API bool CanBite(const FVector& From, const FVector& Forward, const FVector& Target, float Reach, float HalfAngleDegrees);
}
