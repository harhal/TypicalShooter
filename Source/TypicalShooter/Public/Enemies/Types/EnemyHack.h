// What a finished hack does to its target (enemy tactics R16): one random working slot of its inventory overheats and jams until
// it is cold.

#pragma once

#include "CoreMinimal.h"

class AActor;
struct FGameplayTagContainer;

namespace EnemyHack
{
	/** Server: the slot of the target's inventory that jammed, one of Roles; unset if none of them works and is not jammed. */
	TYPICALSHOOTER_API TOptional<int32> JamRandomSlot(AActor& Target, const FGameplayTagContainer& Roles);
}
